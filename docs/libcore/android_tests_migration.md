# Android libcore test-migration list

This file records the progress of migrating Android libcore's two test trees onto COMO libcore.

- Android test sources:
  - `/home/xilong/Android80/libcore/harmony-tests/src/test/java/org/apache`
  - `/home/xilong/Android80/libcore/jsr166-tests/src/test/java/jsr166`
- Where they migrate to: directories under COMO `test/libcore/` with the same name as the component, and
  targeted binaries under `test/bug_hunting/`.
- Every migrated case notes, in its source file, the Android test class and test method it corresponds to.

**This file is a progress record, not a completion claim.** "Migrated" does not mean "passed". Only a row marked
"migrated and passed" has been both migrated and actually run, and it passed.

**Line-ending convention**: source in this repository uses UNIX LF only (on 2026-11-02 the only 36 CRLF
files were converted; see the commit "repo: make source line endings UNIX LF throughout"). Files written after that are LF as well.

---

## 1. Inventory

| Test tree | Packages | Files | Test methods |
|---|---:|---:|---:|
| harmony-tests | 36 | 647 | 7331 |
| jsr166-tests | 1 | 93 | 3408 |
| **Total** | **37** | **740** | **10739** |

By package (top 12 of harmony-tests):

| Package | Files | Methods |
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

On the COMO libcore side: 222 interfaces, 121 components, and 115 existing libcore test directories.

## 2. The mapping

Strip the `Test`/`Tests` suffix from an Android test class name and compare it with a COMO component name:

| | Test classes | Test methods |
|---|---:|---:|
| Direct name hit on a COMO component | 94 | 2321 |
| Miss (needs a manual decision) | 646 | 8418 |

Of the 646 misses, most are things COMO has no implementation for (such as `javax.net.ssl`,
`org.xml.sax`, Android-only APIs). Some are cases where the implementation exists but the test class name differs
and the match has to be by behavior rather than by name — that group has not been checked one by one yet.

## 3. Status, component by component

> This table is handwritten and goes stale (the counting note below is itself in the middle of refreshing numbers). **Alignment
> by test class and method count follows `docs/libcore/migration_status.md`** — that page is counted by `tools/libcore_migration_status.py`
> from the two Android test trees and the `TEST(…)` calls in this repository. Rerun it after each full suite.
> It only reports "how many, and how many line up". Why something was not migrated is still in this file, `jsr166_tests_migration.md`,
> and `libcore_gap.md`.

| COMO component | Android test class | Android method count | Existing COMO test count | Status | Note |
|---|---|---:|---:|---|---|

> "Existing COMO test count" is a snapshot and goes stale. Refresh rule: **same-named test directory (
> `test/libcore/**/<component name with the leading C removed and lowercased>`)**, every .cpp under it, the number of `^TEST(` lines
> — count only the libcore copy. Do not include the same-named directory under `test/bug_hunting/`, or the probe's
> cases get counted in (CCollections would gain an extra 30, and CArray and CUUID would each gain a stretch). This round, by this
> rule, refreshed 10 rows (CVector 16→19, CInteger 8→22, CLong 7→17, CFloat 11→18,
> CDouble 12→18, CByte 7→14, CHashtable 21→35, CHashMap 29→60, CShort 7→13,
> CBoolean 4→9). All of them are numbers that were not updated after cases were added in earlier rounds.
> The rule is unchanged. On 2026-10-26 another 28 rows were refreshed (CClass 7→40, CLinkedList 27→64, CConcurrentLinkedQueue 12→36, CConcurrentHashMap 30→48, CStringBuilder 13→25, CVector 26→27, CInteger 25→27, CLong 20→22, CString 8→13, CStringBuffer 10→13, CHashMap 62→63, CLinkedHashMap 23→24, CProperties 44→45, CBitSet 27→29, CDate 15→16, CBigInteger 66→67, CLocale 19→21, CFormatter 16→18, CSimpleTimeZone 8→9, CAtomicInteger 14→20, CAtomicLong 13→19, CAtomicBoolean 7→11, CBufferedWriter 12→13, CCollections 10→11, CField 4→5, CMethod 4→5, CConstructor 4→5, CSimpleEntry 7→8). All of them are numbers that were not updated after cases were added in earlier rounds.
>
> Another six rows have **no same-named directory** under this rule, so the numbers were not moved: the 16 cases of `CThread` are scattered across
> the `threadgroup` and `runtime` directories; the 28 cases of `CDataInputStream` and `CDataOutputStream`
> are all in the one directory `io/datastream`; the 13 cases of `CRandom` are in `util/random`
> (the 4 cases in `util/concurrent/random` are a different class); the cases of `CStringReader` and `CCharArrayReader`
> are in `io/reader` (4 cases and 2 cases). By the rule, each of their same-named directories is 0.
> **Forcing the directory name onto these rows counts them wrong. Do not run the same script over them.**
| CCollections | CollectionsTest | 53 | 11 | partially migrated | This round: 2 cases (the whole unmodifiableSortedMap family refuses mutation, and the toString of HARMONY-552);
                     1 case red before the change: `CreateUnmodifiableSortedMap` was a **stub that returns null** (Collections.h
                     used to say `{ return nullptr; }`). `UnmodifiableSortedMap` is now implemented (see §5.7).
                     COMO has no static methods such as binarySearch/sort/shuffle/rotate/max/min/frequency.
                     What can be migrated is only the unmodifiable-wrapper family and the synchronized-wrapper family. See §3.5 |
| CTreeMap | TreeMapTest | 99 | 43 | partially migrated | Earlier rounds: the null-key defect is fixed; subMap(from>to) should refuse but answered NOERROR (fixed, see §5.4).
                     This round, 1 case: `test_subMap_NullTolerableComparator` — **whether a window endpoint is a key that can be asked about is for the comparator to say**.
                     COMO used to reject a null endpoint in every case, including the kind where the comparator accepts null (fixed, see §5.8). Another 8 cases this round (comparator/containsValue/whether each end is included/the interval of a descending window/equals/both ends of an empty window/contains of entrySet/walking past the end), all passed; `test_remove_throwsWhenNotComparable` is not migrated. The reason is at the end of the test file and in §8.1. 58 methods remain unmigrated. See §3.6. Batch 35 also stood up a java.util.TreeMap reference oracle (§6.16), 8578 lines compared value by value, 42→43 cases, **no defect caught** |
| CLinkedList | LinkedListTest | 94 | 64 | partially migrated | Earlier rounds, 5 cases (two families on an empty list, element-index vs position-index bounds, deque round trip); this round, 1 case fills in addAll of a list onto itself (the implementation snapshots with ToArray first, the same as Java); the 46 jsr166 cases are not migrated |
| CDecimalFormat | DecimalFormatTest | 75 | 13 | partially migrated | This round, 1 case pins the linkage rule of the four digit counts (a negative is clamped to 0, the high and low bounds push against each other, and the upper bound is Integer.MAX_VALUE); formatting and parsing are still delegated to ICU. See §6 |
| CCharacter | CharacterTest | 70 | 15 | partially migrated | This round: 7 cases (getNumericValue including fullwidth letters, a full-table round trip of digit/forDigit, case, code-point bounds, isMirrored); another 48 methods, plus the _I series and the surrogate-related ones, are not migrated |
| CTreeSet | TreeSetTest | 62 | 20 | partially migrated | This round: 1 case for the equals/hashCode contract; found and fixed 1 case where headSet/tailSet/subSet dropped the map's answer. Batch 34 also stood up a java.util.TreeSet reference oracle (§6.15), 5251 lines compared value by value, 19→20 cases, and fixed two sites (§5.29) |
| CVector | VectorTest | 61 | 27 | partially migrated | This round (batch 25): 7 cases, compared value by value with that Android java.util.Vector; fixed AddAll failing to record its change, a crash when a defunct window is asked for its text, and the two families where SubList and IndexOf answered wrong (§5.18 through §5.20). See §6.6. Earlier rounds: 2 cases of the equals/hashCode contract. This round: 3 cases (`test_toString`'s
                     self-reference, "[]", and a null element), **all passed** — `AbstractCollection::ToString`
                     follows java/util/AbstractCollection.java and writes `(this Collection)`, and a run actually produces it.
                     The other old APIs (addElement/elementAt/setElementAt/removeElement(At)/first(Last)Element/
                     capacity/setSize/trimToSize/ensureCapacity/copyInto/clone) were read against the Java source this round, one by one,
                     and they match; the cases were already there. What remains, including `Clear` and `ContainsAll`/`RetainAll`, has not been checked one by one |
| CMath | MathTest | 60 | 20 | migrated and passed | This round: 8 boundary cases; the implementation is correct |
| CFile | FileTest | 59 | 17 | partially migrated | Earlier rounds: the path-shape table of the existing cases was filled from six shapes to eleven (trailing slash, double slash, empty path). On 2026-10-24 another comparison was added that asks the same series of questions, one by one, against Java (55 lines, see §6.19): construct twice, directory, list, delete, rename, time, hidden, permission bits, free space, canonical, all the same as Java (the 15 previously written in this column was two behind: before this round there were already 16 cases)
                     This round: 4 cases (double-slash folding in getAbsolutePath, the three answers of list, hashCode/equals/toString,
                     File((File)null, child) equals File(child)), **all passed** — this layer was moved line by line from
                     java/io/UnixFileSystem.java and checked one by one. One more case, written here, was red before the change: every `List()`
                     mallocs a `dirent64 + PATH_MAX` buffer that **nobody uses and nobody returns** (4400
                     bytes per case). It was deleted. See §5.9. 54 methods remain unmigrated. See §3.7 |
| CConcurrentHashMap | ConcurrentHashMapTest | 54 | 48 | not yet migrated | This round (batch 62): another pass, line by line, against 4268 lines of Java reference values (java.util.concurrent.ConcurrentHashMap of the local JDK). One site was caught and fixed (a load factor that is not a count is not rejected). See `docs/libcore/jsr166_tests_migration.md` §6.29 |
| CStringBuilder | StringBuilderTest | 52 | 26 | partially migrated | This round: 5 cases. 5/5 red before the change: appending or inserting a floating-point number used `"%f"`
                     (`sb.append(1F)` wrote "1.000000", and NaN wrote "nan"), while java/lang/StringBuilder
                     hands the value to Float.toString/Double.toString — changed to StringUtils::ToString. See §5.10.
                     Along the way: that same place, one level down, also produced two reds on the instance ToString of CFloat/CDouble (the same fault),
                     and two reds where GetCharAt/GetChars stop on NUL, return NOERROR, and do not write the out-parameter.
                     See §5.10. 47 methods remain unmigrated. See §3.8 |
| CInteger | IntegerTest | 51 | 27 | partially migrated | The static batch was in earlier rounds (16→22); this round adds 3 cases on the instance side: the whole conversion table (11 values × six
                     conversions × text; Float/Double compared by bits), the hash is the number it holds, and a box of another type does not equal it. See §6.2 |
| CArrayList | ArrayListTest | 50 | 34 | partially migrated | This round: 18 methods migrated (six families of addAll, adding itself, a HashSet source, clone, a self-referential toString,
                     trimToSize and fail-fast, the limit contract of three iterators, ensureCapacity,
                     lastIndexOf, delete by object), 16→33 cases; plus 1 case that was not migrated in. It is a
                     regression written for the out-of-bounds read in RemoveRange found by §5.6. 32 methods remain unmigrated (12
                     do not apply, see §7.5) |
                    regression written for the out-of-bounds read in RemoveRange found by §5.6. Batch 33 also stood up a
                    java.util.ArrayList reference oracle (§6.14), 4860 lines compared one by one, 33→34 cases,
                    and fixed two sites (§5.28). 32 methods remain unmigrated (12
| CSimpleDateFormat | SimpleDateFormatTest | 48 | 24 | not yet migrated |  |
| CURI | URITest | 45 | 21 | partially migrated | This round adds 8 cases (component table, rejection list, normalize,
                     resolve, relativize, comparison matrix, equals, hashCode). See §6.3 |
| CLong | LongTest | 44 | 22 | partially migrated | Same as CInteger: 3 cases on the instance side this round. The hash one folds the high half into the low half, so Long(-1)
                     answers 0 while Long(1<<32) answers 1. See §6.2 |
| CProperties | PropertiesTest | 42 | 45 | partially migrated | This round, 13 cases (§6.8), and three sites fixed (§5.24)| This round, two batches, 10 cases in all (XML 5 + name/default/save/comment/null 5). See §5.12 | This round, 5 cases (storeToXML/loadFromXML, previously 0 cases). See §5.12 | The existing 21 cases already cover constructors, the default-value chain, propertyNames (including defaults),
                     stringPropertyNames, load/store/save/list, escaping and continuation lines (this round checked only the "case name → implementation"
                     layer, and did not recheck the assertions one by one, and did not run them). What remains is loadFromXML/storeToXML (COMO has an implementation,
                     harmony-tests has no cases) and the 12 escaping scenarios of store, not migrated.
                     This round also checked two sites: the escaping in SaveConvert matches java/util/Properties.java line by line;
                     the continuation-line handling of LineReader::ReadLine is the same as Java (it is implemented) |
| CArrayDeque | ArrayDequeTest | 41 | 15 | partially migrated | This round (batch 66): 2 cases + 77 lines of Java reference values (`n`/`nr`/`nc`, three ways to construct, fourteen entry points for entering and leaving at both ends, delete by value, size/isEmpty/contains/clear/toArray/toString, four forms of addAll, walking in both directions and the get/remove on that walk, growing around the ring, using itself as an element). Fixed one site: an empty deque adding itself must not answer ConcurrentModificationException. See §5.36, §6.24 |
| CThread | ThreadTest | 39 | 16 | partially migrated | The 16 cases are scattered across directories such as threadgroup/runtime/client. Counting by class name misses it |  |
| CFloat | FloatTest | 38 | 19 | migrated and passed | Earlier rounds: 4 cases (bit semantics of equals/compareTo; 4/4 red before the change).
                     This round, 1 case: the instance ToString used to go through `"%f"` (1.5f wrote "1.500000"; Java writes "1.5"),
                     which is not the same answer as this coclass's own static method — changed. See §5.10.
                     The three assertions of the existing TestToString used to lock in that `%f`. They were changed to Java's answers along with it.
                     That change is the "changed an existing test" note at the end of §5.10 |
| CDouble | DoubleTest | 38 | 19 | migrated and passed | Earlier rounds: 4 cases (bit semantics of equals/compareTo; 4/4 red before the change).
                     This round, 1 case: the Double version of the same thing (1.5 used to write "1.500000"). The three assertions of the existing TestToString were changed the same way |
| CBigDecimal | BigDecimalTest | 38 | 48 | not yet migrated |  |
| CConcurrentLinkedQueue | ConcurrentLinkedQueueTest | 38 | 36 | not yet migrated |  |
| CByte | ByteTest | 37 | 17 | partially migrated | Same as CInteger: 3 cases on the instance side this round. The conversion table is the widening end (-128 widened to int is still
                     -128; the sign must not be dropped). See §6.2 |
| CDecimalFormatSymbols | DecimalFormatSymbolsTest | 37 | 7 | not yet migrated |  |
| CHashtable | HashtableTest | 37 | 36 | partially migrated | This round (batch 61): 1 case, 2880 lines of Java reference values (the 17th `and16` base). Walk order, both enumerations, and neither keys nor values may be null; the implementation is entirely correct. See `docs/libcore/jsr166_tests_migration.md` §6.28 |
                     values-view deletion passes through, keySet deletion and a second deletion, keySet iterator ISE/NSEE);
                     the implementation is entirely correct, see §6; plus 1 case, 3718 lines of Java reference values (walk order and the oldest pair, see the end of §6). 29 methods remain unmigrated (5 do not apply, see §7.8) |
| CPrintWriter | PrintWriterTest | 35 | 19 | partially migrated | This round, 7 cases. See §5.26, §6.10 |
                     (print/println value by value, autoFlush, built on a stream, after close, append,
                     the family that is rejected) |
| CLinkedHashMap | LinkedHashMapTest | 33 | 24 | partially migrated | This round: 4 cases (a null key shares a bucket with Integer(0), entrySet deletes by value including a null key, access order of 100 entries
                     is rearranged, and clones of an access-order map each keep their own order); the implementation is entirely correct, see §6. 29 methods remain unmigrated
                     (11 do not apply, see §7.8) |
| CBigInteger | BigIntegerTest | 32 | 67 | partially migrated | Earlier rounds: 13 constructor-boundary cases + 5 conversion cases |
| CBitSet | BitSetTest | 32 | 29 | partially migrated | Earlier rounds, 3 cases; this round, 10 cases (see §6), character for character the same as the JDK, no defect |
| CDate | DateTest | 32 | 16 | partially migrated | This round, 6 cases (137 lines of reference values). See §6.11; two differences are not
                     at the date layer (the timezone data). See §8.6, §8.7 |
| CClass | ClassTest | 31 | 43 | not yet migrated |  |
| CField | FieldTest | 31 | 5 | not yet migrated |  |
| CHashMap | HashMapTest | 31 | 63 | partially migrated | This round: 9 cases (self-referential toString, hashCode equal to the sum of the pairs, deletion hands back the old value and "this key is not present",
                     a null key and Integer(0), the values view, entrySet equality of two maps, deleting a pair whose value is null from the view,
                     putAll of 30000 pairs growing the table, building a map from another map including a null key and a null value); the implementation is entirely correct,
                     see §6. A mutation check was also done (the old value that Remove hands back was changed to empty, and 3 cases went red at once).
                     23 methods remain unmigrated (10 do not apply, see §7.9) |
| CPrintStream | PrintStreamTest | 30 | 21 | not yet migrated | This round, 5 cases (print/println value by value, autoFlush, after close, append). See §6.9; one site fixed. See §5.25 |  |
| CShort | ShortTest | 28 | 16 | partially migrated | Same as CInteger: 3 cases on the instance side this round. See §6.2 |
| CLocale | LocaleTest | 27 | 21 | not yet migrated |  |
| CMessageFormat | MessageFormatTest | 24 | 31 | partially migrated | This round (batch 23): 9 cases, compared value by value with that Android java.text.MessageFormat; GetHashCode fixed (§5.16). See §6.4 |
| CSimpleTimeZone | SimpleTimeZoneTest | 24 | 9 | partially migrated | This round, 2 cases (766 lines of reference values: what each of seventeen zones says, twelve instants, the conversion instant and the millisecond before it, rejected rules); one site fixed. See §5.27. Value-by-value comparison in §6.12 |
| CGregorianCalendar | GregorianCalendarTest | 24 | 20 | partially migrated | This round, 1 case (4076 lines of reference values: seven constructors, each of seventeen fields asked one by one, add/roll over every field × seven amounts, both sides of a leap year and of the cutover day, the wide and narrow bounds of each field, clone and comparison with each other, rejected spellings); no defect caught. See §6.13 |
| CFormatter | FormatterTest | 24 | 18 | not yet migrated |  |
| CInetAddress | InetAddressTest | 21 | 9 | not yet migrated |  |
| COutputStreamWriter | OutputStreamWriterTest | 21 | 14 | not yet migrated |  |
| CString | StringTest | 20 | 13 | not yet migrated |  |
| CArray | ArrayTest | 20 | 6 | not yet migrated |  |
| CMethod | MethodTest | 20 | 6 | not yet migrated |  |
| CAtomicLong | AtomicLongTest | 20 | 19 | not yet migrated | This round (batch 64): another pass, line by line, against 1311 lines of Java reference values (java.util.concurrent.atomic.AtomicLong of the local JDK). The same line by line, no defect caught. See `docs/libcore/jsr166_tests_migration.md` §6.31 |
| CAtomicInteger | AtomicIntegerTest | 20 | 20 | not yet migrated | This round (batch 63): another pass, line by line, against 1311 lines of Java reference values (java.util.concurrent.atomic.AtomicInteger of the local JDK). The same line by line, no defect caught. See `docs/libcore/jsr166_tests_migration.md` §6.30 |
| CSystem | SystemTest | 19 | 4 | not yet migrated |  |
| CDataInputStream | DataInputStreamTest | 19 | 28 | partially migrated | The 28 cases are in the datastream directory, shared with DataOutputStream — counting by class name misses it |  |
| CThreadGroup | ThreadGroupTest | 18 | 5 | not yet migrated |  |
| CStringBuffer | StringBufferTest | 18 | 14 | not yet migrated |  |
| CDateFormatSymbols | DateFormatSymbolsTest | 18 | 6 | not yet migrated |  |
| CUUID | UUIDTest | 18 | 19 | partially migrated | This round (batch 24): 7 cases, compared value by value with that Android java.util.UUID; FromString fixed (§5.17). See §6.5 |
| CHashSet | HashSetTest | 18 | 19 | partially migrated | Batch 36 stood up the same reference oracle (§6.17) and compared value by value against java.util.HashSet, 2686 lines, 18→19 cases, **no defect caught** |
| CModifier | ModifierTest | 17 | 5 | not yet migrated |  |
| CChoiceFormat | ChoiceFormatTest | 16 | 19 | partially migrated | This round (batch 26): 8 cases, compared value by value with that Android java.text.ChoiceFormat; along the way its three static methods (nextDouble/previousDouble) were added onto `ChoiceFormatStatic::Class`; fixed the non-numeric number taking the wrong segment, negative infinity being neither readable nor writable, and the hash not being Java's (§5.21, §5.22, §5.23). See §6.7. |
| CConstructor | ConstructorTest | 15 | 6 | not yet migrated |  |
| CDataOutputStream | DataOutputStreamTest | 15 | 28 | partially migrated | Same as above; shares the datastream directory with DataInputStream |  |
| CFileOutputStream | FileOutputStreamTest | 15 | 14 | not yet migrated |  |
| CLinkedHashSet | LinkedHashSetTest | 15 | 16 | partially migrated | This round: 1 case, 3170 lines of Java reference values (the order of a walk and of the array that is handed out); the implementation is entirely correct. See `docs/libcore/jsr166_tests_migration.md` §6.27 |
| CBufferedReader | BufferedReaderTest | 14 | 8 | partially migrated | This round, 8 cases (see §6), character for character the same as the JDK, no defect |  |
| CStringTokenizer | StringTokenizerTest | 14 | 12 | migrated and passed | This round, 12 cases; every expected value was read on the local JDK (see §5.15). 1 case red before the change: `NextToken` given an empty delimiter set does not reject it, and hands the whole remaining string out as one token (fixed, see §5.15) |
| CFileInputStream | FileInputStreamTest | 13 | 10 | not yet migrated |  |
| CBufferedInputStream | BufferedInputStreamTest | 13 | 17 | not yet migrated |  |
| CRandom | RandomTest | 13 | 13 | migrated and passed | This round, 13 cases; every expected value was read value by value from the local JDK (see §6). Along the way, the evaluation order of the two halves of `NextDouble` and the Logger::E of `NextInteger` were fixed (see §5.14) |
| CBoolean | BooleanTest | 12 | 11 | partially migrated | This round, 2 cases on the instance side: the hash is the two numbers 1231/1237 rather than the value it holds, and a box of another type
                     does not equal it. Boolean has none of the Number conversion family. The instance side is complete here. See §6.2 |
| CStringWriter | StringWriterTest | 11 | 9 | not yet migrated |  |
| CFieldPosition | FieldPositionTest | 10 | 12 | not yet migrated |  |
| CBufferedOutputStream | BufferedOutputStreamTest | 10 | 14 | not yet migrated |  |
| CInputStreamReader | InputStreamReaderTest | 10 | 7 | not yet migrated |  |
| CPushbackInputStream | PushbackInputStreamTest | 10 | 22 | not yet migrated |  |
| CSimpleEntry | SimpleEntryTest | 10 | 8 | not yet migrated |  |
| CObservable | ObservableTest | 10 | 2 | not yet migrated |  |
| CSimpleImmutableEntry | SimpleImmutableEntryTest | 10 | 10 | not yet migrated |  |
| CAtomicBoolean | AtomicBooleanTest | 10 | 11 | not yet migrated |  |
| CStringReader | StringReaderTest | 9 | 0 | not yet migrated |  |
| CBufferedWriter | BufferedWriterTest | 9 | 13 | not yet migrated |  |
| CThreadLocal | ThreadLocalTest | 8 | 5 | not yet migrated |  |
| CParsePosition | ParsePositionTest | 8 | 9 | not yet migrated |  |
| CCharArrayReader | CharArrayReaderTest | 8 | 0 | not yet migrated |  |
| CByteArrayInputStream | ByteArrayInputStreamTest | 7 | 13 | not yet migrated |  |
| CStack | StackTest | 7 | 12 | already covered | This round +1: reference oracle and10, 14 segments asked and answered, no defect caught,
                     see §6.11 | Checked this round: the existing 11 cases cover all 7 methods of Android StackTest
                     (empty/peek/pop/push/search/size/constructor). The implementation matches java/util/Stack.java line by line:
                     `search` answers `size - lastIndexOf` (counted from the top, starting at 1). peek/pop on an empty stack answer
                     EmptyStackException. This row previously said "not yet migrated", which was stale |
| CDirectByteBuffer | DirectByteBufferTest | 6 | 16 | not yet migrated |  |
| CRuntime | RuntimeTest | 5 | 6 | not yet migrated |  |
| CInetSocketAddress | InetSocketAddressTest | 5 | 8 | not yet migrated |  |
| CAttributedCharacterIteratorAttribute | AttributedCharacterIteratorAttributeTest | 4 | 4 | not yet migrated |  |
| CAttributedString | AttributedStringTest | 3 | 12 | not yet migrated |  |
| CFileDescriptor | FileDescriptorTest | 2 | 10 | not yet migrated |  |
| CMathContext | MathContextTest | 1 | 16 | not yet migrated |  |

### 3.1 Method-by-method map of `ArrayListTest` (this round)

`ArrayListTest.java` has 50 test methods in all (the one on line 354 is commented out by Android itself,
and is not counted). The basis for each decision was checked against the COMO implementation: `libcore/src/como/util/ArrayList.cpp`,
`libcore/inc/como/util/ArrayList.h`, `libcore/cdl/como/util/IArrayList.cdl`.

| Line | Method | Status | Note |
|---:|---|---|---|
| 46 | test_Constructor | partial | `subList(50,150)` is already covered by an existing case; the `Support_ListTest` harness does not exist, so the general contract can only be written out by hand |
| 59 | test_ConstructorI | migrated and passed | already covered by an existing case (including `-1` → `E_ILLEGAL_ARGUMENT_EXCEPTION`) |
| 77 | test_ConstructorLjava_util_Collection | partial | the half where each element is the same reference is already covered; `Arrays.asList` has no counterpart |
| 95 | testConstructorWithConcurrentCollection | does not apply | missing "the test side anonymously derives and overrides size()"; and COMO's `Constructor(ICollection*)` reads only `ToArray()`, so that race branch cannot be constructed |
| 104 | test_addILjava_lang_Object | migrated and passed | insert at the head, the middle, and the tail, and `-1`/`size+1` |
| 165 | test_addILjava_lang_Object_2 | migrated and passed | added this round |
| 185 | test_addLjava_lang_Object | migrated and passed | existing case |
| 197 | test_addAllILjava_util_Collection | migrated and passed | added this round (adding itself doubles the list; a collection that contains null is inserted in the middle and at the end) |
| 235 | test_addAllILjava_util_Collection_2 | migrated and passed | added this round (HARMONY-5705 clear/refill, Harmony-5799 insertion position; the `(-1,null)` half changes the assertion to COMO semantics, see below) |
| 303 | test_addAllILjava_util_Collection_3 | migrated and passed | added this round (six kinds of argument; for two of them COMO answers NPE while Java answers IOOBE, see below) |
| 368 | test_addAllLjava_util_Collection | migrated and passed | added this round (including the Harmony-3481 capacity regression) |
| 425 | test_ArrayList_addAll_scenario1 | migrated and passed | added this round |
| 438 | test_ArrayList_addAll_scenario2 | migrated and passed | added this round |
| 450 | testaddAllHarmony5839 | migrated and passed | added this round (after 8 inserts at the head, addAll at position 6 must not produce a null) |
| 472 | test_clear | migrated and passed | existing case |
| 492 | test_clone | migrated and passed | added this round (goes through `ICloneable`; with a null element, identity holds element by element) |
| 514 | test_containsLjava_lang_Object | migrated and passed | existing case |
| 533 | test_ensureCapacityI | migrated and passed | added this round (growing must not move the elements) |
| 566 | test_getI | migrated and passed | existing case |
| 581 | test_indexOfLjava_lang_Object | migrated and passed | existing case |
| 596 | test_isEmpty | migrated and passed | existing case |
| 607 | test_lastIndexOfLjava_lang_Object | migrated and passed | added this round (the last element that is null) |
| 623 | test_removeRange | does not apply | `RemoveRange` is protected and is not in the `IArrayList`/`IList` contract; its implementation defect is reached through `SubList(...)->Clear()`. See §5.6 |
| 680 | test_removeI | partial | delete by index, and out of range, are already covered; the `clone()` half is covered along with 492 |
| 733 | test_setILjava_lang_Object | migrated and passed | existing case |
| 784 | test_size | migrated and passed | existing case |
| 795 | test_toString | migrated and passed | added this round (a self-reference renders as `(this Collection)` and must not recurse without bound; running `Clear()` breaks the self-reference cycle) |
| 805 | test_toArray | migrated and passed | existing case |
| 827 | test_toArray$Ljava_lang_Object | partial | only the half "incompatible type → `E_INTERFACE_NOT_FOUND_EXCEPTION`" can be migrated, and it is covered; "reuse the argument array" and "store null at `[size]`" have no counterpart in COMO (it always allocates a new array) |
| 860 | test_trimToSize | migrated and passed | added this round (an iterator already taken out must fail-fast after trim) |
| 883 | test_trimToSize_02 | migrated and passed | added this round |
| 891 | test_addAll | partial | the growth-rate regression of alternating remove/addAll; the semantics are already covered by 197/368 |
| 929 | test_removeLjava_lang_Object | migrated and passed | added this round (after deleting one at each end, the order of the five that remain) |
| 940 | testAddAllWithConcurrentCollection | does not apply | same as 95 |
| 946 | testAddAllAtPositionWithConcurrentCollection | does not apply | same as 95 |
| 954 | test_override_size | does not apply | missing test-side subclassing plus virtual dispatch of `size()` |
| 976 | test_removeRangeII | does not apply | same as 623 |
| 1013 | test_subclassing | does not apply | same as 954 |
| 1025 | testIteratorAddAfterCompleteIteration | migrated and passed | added this round (the limit contract Android added for b/25867131) |
| 1038 | testHasNextAfterRemoval | migrated and passed | added this round |
| 1057 | testRemoveAllDuringIteration | migrated and passed | added this round (b/27430229) |
| 1066 | test_forEach | does not apply | COMO has no `forEach`, and no `Consumer` |
| 1078 | test_forEach_NPE | does not apply | same as above |
| 1086 | test_forEach_CME | partial | a weak approximation (mutating the table during iteration → `Next` answers CME) already exists as a case |
| 1098 | test_forEach_CME_onLastElement | does not apply | no forEach |
| 1111 | test_forEachRemaining_iterator | does not apply | `IIterator` has only `HasNext/Next/Remove` |
| 1116 | test_spliterator | does not apply | no Spliterator (gap document G-11) |
| 1135 | test_spliterator_CME | does not apply | same as above |
| 1155 | test_removeIf | does not apply | no `Predicate`/`RemoveIf` |
| 1163 | test_sublist_spliterator | does not apply | same as above |

**Migrated 33 / not migrated 17** (of which 12 do not apply and 5 are partial coverage).

**One semantic difference recorded here (it is not a defect, and it is not an expectation rewritten here)**: `AddAll(index, c)`
checks for null before it checks the index (ArrayList.cpp:456 checks null, :459 checks the index), while Java does
`rangeCheckForAdd` first. So `addAll(-1, null)` and `addAll(size+1, null)`: Java answers
`IndexOutOfBoundsException`, and COMO answers `E_NULL_POINTER_EXCEPTION`. Both calls are rejected,
and the list does not move; only the word used differs. The case is written in the words COMO uses now, and the comment states the difference —
the implementation was not changed in order to "match Java", and the assertion was not changed in order to get the migration through.

**A layer added in batch 33 (not migrated method by method)**: another `java.util.ArrayList`
reference oracle was stood up, 4860 lines compared one by one (§6.14), 33 → 34 cases. What it asks is not the boundary of some one method.
It asks "after a series of operations, what does this whole list say" — any difference in any one of the 50 methods above
shows up on some of the lines. Two sites were caught and fixed. See §5.28.

### 3.2 Method-by-method map of `HashtableTest` (this round)

37 lines of `public void test*`. Two of them sit inside Android's own `BEGIN/END`
Android-removed comment blocks (lines 257 and 556), so 35 are actually in effect. Basis:
`libcore/src/como/util/Hashtable.cpp`, `libcore/inc/como/util/Hashtable.h`,
`libcore/cdl/como/util/IHashtable.cdl`. The 15 existing cases plus 14 load-test cases that are already covered are not counted again.

| Line | Method | Status |
|---:|---|---|
| 53 | test_Constructor | partial (the size section is already covered; the `Support_MapTest2` harness has no counterpart) |
| 65 | test_ConstructorI | already covered (TestEveryConstructor) |
| 80 | test_ConstructorIF | already covered (negative capacity / zero load factor → `E_ILLEGAL_ARGUMENT_EXCEPTION`) |
| 108 | test_ConstructorLjava_util_Map | partial (null Map → NPE is already covered; value-reference identity after building the table from a TreeMap is not listed on its own) |
| 129 | test_HashTable_Constructor | **migrated this round** |
| 138 | test_clear | already covered |
| 152 | test_clone | already covered |
| 175/192/210 | test_contains / containsKey / containsValue | already covered (including null → NPE) |
| 231 | test_elements | already covered |
| ~~257~~ | test_elements_subtest0 | does not apply (commented out in the Android source) |
| 293 | test_entrySet | already covered |
| 324 | test_equalsLjava_lang_Object | already covered |
| 334 | test_getLjava_lang_Object | already covered |
| 367 | test_hashCode | **migrated this round** (COMO's `GetHashCode` out-parameter is `Long&`; Java's is int; the sum identity still holds) |
| 382 | test_isEmpty | partial (empty/non-empty is already covered; the concurrent section of 10000 `synchronized(ht)` is not migrated, see §7.8) |
| 419 | test_keys | already covered |
| 444 | test_keys_subtest0 | not migrated (the RI semantics in which enumeration does not check modCount are the opposite of the existing `TestTheWalkIsBrokenByAChangeOfTheTable`; the semantics have to be settled first) |
| 464 | test_keySet | already covered |
| 517 | test_keySet_subtest0 | partial (a second deletion answering false is migrated; the concurrent section of 10000 iterations is not) |
| ~~556~~ | test_keySet_subtest1 | does not apply (commented out in the Android source) |
| 600 | test_putLjava_lang_ObjectLjava_lang_Object | already covered |
| 632 | test_putAllLjava_util_Map | already covered |
| 654 | test_removeLjava_lang_Object | already covered |
| 670/677/684 | test_HashTable_remove_scenario1/2/3 | **migrated this round** |
| 695 | test_size | partial (size is already covered; the concurrent section is not migrated) |
| 730 | test_toString | **migrated this round** (the self-reference half; the `{}` half is already covered) |
| 747 | test_values | **migrated this round** (`values.remove(o)` passes the deletion through to the table; the `Support_Unmodifiable*` section is dropped) |
| 776 | test_entrySet_remove | already covered |
| 810 | test_rehash | does not apply (`Rehash()` is `protected void` and **not virtual**, so it cannot be overridden and observed; there is also no public capacity/threshold accessor. Downgraded to "after growth, everything can be retrieved", already covered by `TestTheTableIsFilledBeyondItsRoom`) |
| 825 | test_keys_elements_keySet_Exceptions | **migrated this round** (ISE/NSEE of the keySet iterator; the enumeration half is already covered) |
| 898/909/917 | test_forEach / _NPE / _CME | does not apply (`IMap.cdl` has no ForEach, and no `BiConsumer`) |

**6 cases newly migrated this round, covering 7 methods.**

### 3.3 Method-by-method map of `LinkedHashMapTest` (this round)

All 33 methods are in effect. Basis: `libcore/src/como/util/LinkedHashMap.cpp`,
the .h of the same name, `libcore/cdl/como/util/ILinkedHashMap.cdl`, `HashMap.cpp`.

| Line | Method | Status |
|---:|---|---|
| 73 | test_Constructor | partial (the `Support_MapTest2` section is dropped; empty-map size is already covered) |
| 84 | test_ConstructorI | already covered |
| 105 | test_ConstructorIF | already covered |
| 126 | test_ConstructorLjava_util_Map | already covered |
| 140 | test_getLjava_lang_Object | **migrated this round** (the half where a null key shares a bucket with `Integer(0)`) |
| 159 | test_putLjava_lang_ObjectLjava_lang_Object | **migrated this round** (the same combination) |
| 177 | test_putPresent | already covered (TestAccessOrderMovesEntriesToTheEnd / TestThePairsAreAskedForAndWalkedInThatOrder) |
| 193 | test_putAllLjava_util_Map | already covered |
| 205 | test_putAll_Ljava_util_Map_Null | not migrated (a stub `IMap` whose `entrySet()` answers null has to be written by hand; `PutMapEntries` does not check the `GetEntrySet` out-parameter, and will very likely hit a null dereference on the first call — listed as the call this batch most ought to try, see §8) |
| 225 | test_entrySet | already covered |
| 238 | test_entrySetRemove | **migrated this round** (the half with a null key plus matchValue) |
| 255 | test_keySet | already covered |
| 308 | test_values | partial (the `Support_Unmodifiable*` section is dropped) |
| 334 | test_removeLjava_lang_Object | **migrated this round** (the half that distinguishes a null key from `Integer(0)`) |
| 356 | test_clear | already covered |
| 369 | test_clone | already covered |
| 405 | test_clone_ordered | **migrated this round** |
| 428/458/695 | test_clone_Mock / removeEldestFromSameBucketAsNewEntry / remove_eldest | does not apply (`RemoveEldestEntry` is only `protected virtual`; the `CLinkedHashMap` generated from CDL has no way to override it; the eviction path is therefore at 0% coverage, see §8) |
| 474 | test_containsKeyLjava_lang_Object | **migrated this round** (the null-key half) |
| 491 | test_containsValueLjava_lang_Object | already covered |
| 503 | test_isEmpty | already covered |
| 512 | test_size | already covered |
| 521/583/639 | test_ordered_entrySet / keySet / values | **migrated this round** (a scale of 100 entries, plus rearrangement after the even entries are read; keySet and values follow the same path and are not listed on their own) |
| 714/738/761 | test_forEach / _NPE / _CME | does not apply (no ForEach, no `java.util.function`) |
| 824/855/886 | test_spliterator_keySet / valueSet / entrySet | does not apply (the util side has no Spliterator type) |

**4 cases newly migrated this round, covering 8 methods.**

### 3.4 Method-by-method map of `HashMapTest` (this round)

All 31 methods are in effect. Basis: `libcore/src/como/util/HashMap.cpp`,
`libcore/inc/como/util/HashMap.h`, `AbstractMap.cpp`,
`libcore/cdl/como/util/IHashMap.cdl`, `IMap.cdl`.

| Line | Method | Status |
|---:|---|---|
| 106 | test_Constructor | partial (the `Support_MapTest2` section is dropped; the empty map is already covered) |
| 117 | test_ConstructorI | already covered |
| 137 | test_ConstructorIF | already covered |
| 157 | test_ConstructorLjava_util_Map | **migrated this round** (the half with a null key and a null value) |
| 175 | test_clear | already covered |
| 197 | test_clone | already covered |
| 243 | test_containsKeyLjava_lang_Object | already covered |
| 260 | test_containsValueLjava_lang_Object | partial (the values-view case this round checked it along the way) |
| 272 | test_entrySet | already covered (the view is the map; iterator deletion) |
| 292 | test_entrySetEquals | **migrated this round** |
| 301 | test_removeFromViews | **migrated this round** |
| 315 | test_getLjava_lang_Object | **migrated this round** (the half null key vs `Integer(0)`; HARMONY-206's `ReusableKey` needs a custom mutable key and is not migrated) |
| 346 | test_isEmpty | already covered |
| 355 | test_keySet | already covered |
| 408 | test_putLjava_lang_ObjectLjava_lang_Object | already covered |
| 479 | test_putAllLjava_util_Map | already covered (the stub-`MockMap` half is not migrated, see §7.9) |
| 496 | test_putAllLjava_util_Map_Null | not migrated (it needs a stub `IMap` on which `GetEntrySet` answers an error; it is confirmed that `PutMapEntries` guards "answers null" and does not guard "answers an error", see §8.3) |
| 513 | test_putAllLjava_util_Map_Resize | **migrated this round** (10000 + 20000 pairs; the keys were changed to the fixed range 0..29999 rather than `Random(666)`, so key collisions do not make the size assertion unstable) |
| 542 | test_removeLjava_lang_Object | **migrated this round** (hands back the old value, "this key is not present", null key vs `Integer(0)`; the treeify/untreeify section of 32768 entries is below) |
| 586 | test_size | already covered |
| 595 | test_values | **migrated this round** (the `Support_Unmodifiable*` section is dropped) |
| 621 | test_toString | **migrated this round** (the `m.put(m, m)` self-reference) |
| 651 | test_Map_Entry_hashCode | **migrated this round** |
| 682 | test_EntrySet | not migrated (`MockEntry` is an inner class on the test side; the equivalent "contains/remove with an equal pair" was already checked this round with `CSimpleEntry` in the LinkedHashMap batch) |
| 697/720/743 | test_forEach / _NPE / _CME | does not apply (no `ForEach`, no `BiConsumer`) |
| 821/854/886 | test_spliterator_keySet / valueSet / entrySet | does not apply (no Spliterator type) |
| 960 | testSerializationSelf | does not apply (COMO has no Java serialization) |

**9 cases newly migrated this round, covering 10 methods.**

Two notes:

- The treeify/untreeify of 32768 entries inside Android's `test_removeLjava_lang_Object` (a bucket becomes a tree, then a deletion from
  the tree) cannot be migrated: the test side would have to build a key class that "hashes the same but is not equal", and the COMO test side has no
  such mechanism. COMO's `TreeifyBin`/`RemoveTreeNode` are implemented (`HashMap.cpp:449`,
  `TreeNode.cpp`), but this path **has no test coverage at all**. Recorded here as unsettled.
- `test_putAllLjava_util_Map_Resize` originally used `Random(666)` to produce 30000 random keys. Random keys
  can repeat, and then the size assertion is unstable. They were changed to the fixed range `0..29999`. Growth still happens, and only then can the assertion be pinned —
  this rewrites the case so that it is more stable. It does not weaken the assertion.

### 3.5 Method-by-method map of `CollectionsTest` (this round)

53 methods. Basis: which static methods `Collections` actually has in `libcore/inc/como/util/Collections.h`
— this family is judged by what COMO has, not by guessing from the class name.

**What COMO does not have (26, do not apply)**: `binarySearch` ×3, `copy` ×2, `fill`, `max` ×2,
`min` ×2, `nCopies`, `shuffle` ×3, `sort` ×2, `replaceAll`, `rotate` ×2,
`indexOfSubList` ×2, `lastIndexOfSubList` ×2, `list(Enumeration)`,
`checkType`, `newSetFromMap`, `asLifoQueue`, and two `testSerializationSelf_*`
(no serialization). The only table-mutating actions inside `Collections` are `Reverse` and `Swap`, plus
the wrappers `CreateUnmodifiableSet/List/SortedMap`, `CreateSynchronizedCollection/Set/List`,
`CreateSingletonMap`, `EmptyXxx`, and `ReverseOrder`.

**Already covered by 8 cases**: `test_reverse` (115), `test_swap` (172),
`test_unmodifiableSet` (219), `test_unmodifiableList` (278),
`test_synchronizedCollection/List/Set` (343), `test_emptyList/Set/Map` (429),
`test_singletonMap` (507), `test_reverseOrder` (551).

| Line | Method | Status |
|---:|---|---|
| test_unmodifiableSortedMapLjava_util_SortedMap | **migrated this round** (red before the change, see §5.7) |
| test_unmodifiable_toString_methods | **migrated this round** (only the collection half is migrated; the map half needs `unmodifiableMap`, which COMO does not have) |
| test_unmodifiableCollectionLjava_util_Collection | partial (there is no `CreateUnmodifiableCollection` factory; the `set` and `list` cases are already covered) |
| test_unmodifiableMap_LinkedHashMap / test_unmodifiableMap | does not apply (no `unmodifiableMap` factory) |
| test_unmodifiableSortedSet / test_synchronizedSortedMap / test_synchronizedSortedSet | does not apply (no corresponding factory) |
| test_singleton / test_singletonList | does not apply (there is only `CreateSingletonMap`) |
| test_emptyList | already covered |
| test_checkType_* | does not apply (no checked wrapper) |

**2 cases newly migrated this round, covering 2 methods.**

### 3.6 Method-by-method map of `TreeMapTest` (this round)

99 methods. Basis: `libcore/src/como/util/TreeMap.cpp`,
`libcore/inc/como/util/TreeMap.h`. Coverage is judged by what each of the existing 33 cases asserts.

**Do not apply (4)**: `test_forEach`, `test_forEach_NPE`, `test_forEach_CME` (no
`ForEach`), `test_SubMap_Serializable` (no Java serialization).

**Newly migrated this round (1)**: `test_subMap_NullTolerableComparator` (see §5.8).

**Already covered by the existing 33 cases (by Android method name)**: `test_Constructor`,
`test_ConstructorLjava_util_Comparator`, `test_ConstructorLjava_util_Map`, 
`test_ConstructorLjava_util_SortedMap`, `test_clear`, `test_clone`, 
`test_comparator`, `test_containsKeyLjava_lang_Object`, 
`test_firstKey`, `test_lastKey`, `test_firstEntry`, `test_lastEntry`, 
`test_pollFirstEntry`, `test_pollLastEntry`, `test_lowerEntry`, 
`test_lowerKey`, `test_floorEntry`, `test_floorKey`, `test_ceilingEntry`, 
`test_ceilingKey`, `test_higherEntry`, `test_higherKey`, 
`test_navigableKeySet`, `test_keySet`, `test_values`, `test_entrySet`, 
`test_entrySet_contains`, `test_equals`, `test_size`, 
`test_putAllLjava_util_Map`, `test_subMapLjava_lang_ObjectLjava_lang_Object`, 
`test_subMapLjava_lang_ObjectZLjava_lang_ObjectZ`, 
`test_subMap_Iterator`, `test_headMapLjava_lang_Object`, 
`test_headMapLjava_lang_ObjectZL`, `test_tailMapLjava_lang_Object`, 
`test_tailMapLjava_lang_ObjectZL`, `test_descendingMap_subMap`, 
`test_empty_subMap`, `test_invalidKeys`, `test_remove_throwsWhenNotComparable`, 
`test_remove_from_iterator`。

**Still not covered (51)**: `test_containsValueLjava_lang_Object`, `test_getLjava_lang_Object`,
`test_removeLjava_lang_Object`, `test_lastKey_after_subMap`, 
`test_subMap_Iterator2`, `test_subMap_values_size`, `test_values_1`, 
`test_31036`-style boundary combinations, plus a large batch of repeated entries that are "the same method with a different set of data". Most of them
are same-shaped repeats of cases that already exist (different data, the same semantics). This round does not migrate them again, and does not claim that they are covered.

### 3.7 Method-by-method map of `FileTest` (this round)

59 methods. Basis: `libcore/src/como/io/File.cpp`,
`libcore/src/como/io/UnixFileSystem.cpp`, the method list of `como.io.IFile.h`,
and `/home/xilong/Android80/libcore/ojluni/src/main/java/java/io/UnixFileSystem.java`
(`normalize`/`prefixLength`/`resolve`/`getDefaultParent`/`hashCode` were **moved line by line**, and were checked one by one this round).

**Newly migrated this round (4 methods, all passed)**:

| Method | Migrated to |
|---|---|
| `test_getAbsolutePath` | `TheWholePathAskedBackOfWhatWasPutTogether` |
| `test_list` | `WhatAPlaceHoldsIsAnsweredAndWhatIsNotAPlaceIsNot` |
| `test_hashCode` + `test_toString` | `TwoFilesAskedWhetherTheyAreTheSameFile` |
| `test_ConstructorLjava_io_FileLjava_lang_String2` / `_3` | `AChildAskedForWithNoDirectoryAtAllIsAskedForAsItStands` |

Plus one **written here**, `AskingAgainAndAgainDoesNotTakeMoreRoomEachTime` (red before the change, see §5.9).

**Newly migrated in another round (4 cases)**: `test_toURI` and `test_toURI2` were migrated as
`TheUriOfAPlaceIsThePlaceWrittenOutAsOne` and `TheUriAskedOfAPathIsThePathItStandsAt`.
The escaping half is listed on its own as `WhatCannotStandInAUriIsWrittenAsTheBytesOfIt` (the expected value was printed by the local JDK's
`java.io.File.toURI()`, not guessed), plus one written here,
`AUrlAskedOfAPlaceIsRefusedAndNotHandedOverEmpty`. **3/3 red before the change**: the function bodies of `toURI()` and
`toURL()` are empty. They answer NOERROR, and not a single character is written to the out-parameter — see §5.11 for the detail.

**Already covered by the existing 6 cases**: `test_createNewFile`, `test_exists`, `test_delete`,
`test_getParent`/`test_getName` (the comparison table of eleven shapes), part of `test_equalsLjava_lang_Object`,
`test_ConstructorLjava_lang_String` (the various path shapes),
`test_ConstructorLjava_lang_StringLjava_lang_String` (inside the getAbsolutePath case).

**Cannot be done (4)**: `test_serialization_self`, `test_serialization_compatibility`,
`test_objectStreamClass_getFields` (Java object serialization),
`test_ConstructorLjava_net_URI` needs the `java.net.URI` family
(COMO has `IURI` and `File(IURI*)`, but the case wants the classification of URI syntax exceptions, which was not checked this round).

**Can be migrated, but was not done this round (51)**, in two kinds:
- Things the test side has to implement: `test_listLjava_io_FilenameFilter`,
  `test_listFilesLjava_io_FileFilter`, `test_listFilesLjava_io_FilenameFilter`
  (`IFilenameFilter`/`IFileFilter` have to be implemented here; the path by which a filter enters RPC or a callback was not checked this round),
  `test_createTempFile` ×2 (static methods; they are not on `IFile`).
- The rest are read-style cases of "one method, one assertion": `getPath`, `getParentFile`, `getAbsoluteFile`,
  `getCanonicalPath`, `getCanonicalFile`, `isAbsolute`, `isFile`, `isDirectory`, 
  `isHidden`, `length`, `lastModified`, `renameTo`, `mkdir`, `mkdirs`, 
  `deleteOnExit`, `canRead`, `canWrite`, `canExecute`, `setReadOnly`, 
  `setLastModified`, `getFreeSpace`/`getTotalSpace`/`getUsableSpace`, 
  `listRoots`, `compareTo`, `listFiles` (`toURI` and `toURL` were migrated this round; see above), and seven
  `test_ConstructorLjava_io_FileLjava_lang_StringN` (the NPE ones need a null
  child — a COMO `String` cannot be a null reference, so that half cannot be done, see §7).

### 3.8 Method-by-method map of `StringBuilderTest` (this round)

52 methods. Basis: `libcore/src/como/core/AbstractStringBuilder.cpp`
(944 lines, a UTF-8 rewrite of `java/lang/AbstractStringBuilder.java`: internally there are two counts, the byte count
`mByteCount` and the character count `mCount`), and
`/home/xilong/Android80/libcore/ojluni/src/main/java/java/lang/AbstractStringBuilder.java`。

**Newly migrated this round (5 methods, 5/5 red before the change)**:

| Method | Migrated to |
|---|---|
| `test_appendF` | `WhatIsAppendedOfAFloatIsTheNumberWrittenOut` |
| `test_appendD` | `WhatIsAppendedOfADoubleIsTheNumberWrittenOut` |
| `test_insertIF` | `AFloatPushedInTheMiddleIsTheSameText` |
| `test_insertID` | `ADoublePushedInTheMiddleIsTheSameText` |
| `test_setLengthI` | `ALengthAskedForBeyondTheTextIsFilledOutWithNothing` |

**Already covered by the existing 8 cases**: `test_appendZ`, `test_appendC`, `test_appendI`, `test_appendL`,
`test_appendLjava_lang_String`, `test_appendLjava_lang_CharSequence`, 
`test_insertILjava_lang_String`, `test_insertIC`, `test_deleteCharAtI`, `test_capacity`, 
`test_indexOfLjava_lang_String`。

**One I once suspected wrongly (recorded)**: `test_insertIF` asserts `"-1.00000"`, which looks like an answer from `%f`.
I nearly took it as Android contradicting itself — the fixture is actually `"0000"`, and inserting `"-1.0"` at the front produces
`"-1.00000"` (the length of 8 matches as well). **When a value looks wrong, concatenate the strings on both sides first.**

**Can be migrated, but was not done this round (39, mostly one method and one assertion)**: `test_reverse` (a multibyte character is also reversed as a whole
character, not by byte; the code was read and it is correct, and no case was written), `test_getCharsII$CI`,
`test_subSequenceII`, `test_trimToSize`, `test_deleteII`, `test_replaceIILjava_lang_String`, 
the other half of `test_indexOfLjava_lang_String`, `test_appendLjava_lang_Object` (a null argument —
a COMO `String` has no null reference that can be passed, so that half cannot be done, see §7),
`test_appendCodePointI`, `test_append$CII`, `test_appendLjava_lang_CharSequenceII`, 
`test_insertI$CII`, `test_insertILjava_lang_CharSequenceII`, `test_insertILjava_lang_Object`，
and a few constructor cases such as `StringBuilder(CharSequence)` / `readObject`.


### 6.19 One whole series of questions about CFile, the same as Java line by line (2026-10-24, 55 lines)

Reference oracle `/home/xilong/hd8t/tmp/jprobe/F67.java` → `f67.txt`. Inside a temporary directory it asks the same series of questions:
create a new file twice, write five bytes, `mkdir` on a directory that already exists and on a deep path whose parent is missing, `mkdirs`
twice, `mkdir` onto a file, listing (`list` / `listFiles`, and **asking a file, and asking a name that does not exist**),
delete a non-empty directory, delete a file twice, delete an empty directory, delete one that does not exist, rename onto an empty name, rename onto a name already taken,
rename into a place whose directory is missing, `setLastModified` and `lastModified` (including one that does not exist), `.hidden` and an ordinary name's
`isHidden`, the four permission bits (`canWrite` is false after `setReadOnly`, `setWritable(true)` brings it back,
`canExecute` is true after `setExecutable(true)`), the three positive numbers of `getFreeSpace`/`getTotalSpace`/
`getUsableSpace` and two size relations, `getAbsoluteFile().isAbsolute()`, and
no `..` inside `getCanonicalPath()`.

**The same on all 55 lines, one by one. Nothing that answered wrong was caught.** Two places **say it differently and mean the same thing**. Both are recorded:

1. **Java's "none" is, on this side, "hand back an array that holds empty"**: ask a file, or a name that does not exist,
   "what do you hold". Java answers `null`. This side answers an `Array` whose `IsNull()` is true. The existing case
   `WhatAPlaceHoldsIsAnsweredAndWhatIsNotAPlaceIsNot` wrote this contract down long ago ("the place exists
   but what is inside it is empty" and "there is no such place" are two answers). The new case folds `IsNull()` to `~` and then compares.
2. **`Delete` accepts `[out] Boolean* = nullptr`, but the implementation rejects a null out-parameter** (`VALIDATE_NOT_NULL`).
   The contract comment originally said it answers `E_ILLEGAL_ARGUMENT_EXCEPTION`. What was measured is what `VALIDATE_NOT_NULL` gives:
   `E_POINTER_NULL_EXCEPTION`. That sentence of the comment was changed to the measured code (`IFile.cdl`). The lesson is the same as in the earlier batches:
   **an error code written in a comment has to be the one the macro actually produces**, not one guessed from the meaning.

All 3 mutation groups went red (`/home/xilong/hd8t/tmp/mut68.py`): `isHidden` always answers false (line 37),
renaming onto a name already taken is rejected (lines 29 and 30), and asking a file "what do you hold" answers an empty array rather than "none"
(lines 18, 19, and 20).

## 4. Summary of how the migration was carried out

| Round | Target | Cases added | Result |
|---|---|---:|---|
| Earlier rounds | CTreeMap / CBitSet / CBigInteger | 35 | the headMap/tailMap defect of TreeMap is fixed |
| Previous round | CDouble / CFloat / CMath | 16 | Double 4/4 and Float 4/4 were red before the change; all passed |
| This round | CCharacter | 7 | 7/7 passed; the implementation is correct. See "an expectation that was written wrong" below |
| This round | CLinkedList | 5 | 5/5 passed; the implementation is correct |
| This round | CVector | 2 | 2/2 passed; the implementation is correct (equals/hashCode had zero coverage before this) |
| This round | CTreeSet | 2 | 1 case red before the change (fixed, see §5.3); the equals/hashCode case passed |
| This round | CTreeMap | 2 | 1 case red before the change (fixed, see §5.4); 1 case passed |
| This round | CTreeMap | 1 | the contract that a view keeps hold of the parent map (see §5.5; it passed both before and after the change) |
| This round | CTreeMap | 4 | 4/4 passed; the implementation is correct, including 1 case where the order assertion was first written backwards (see §6.1) |
| This round | CLinkedList | 1 | passed; addAll of a list onto itself. The implementation is correct (until then, the only addAll situation not covered) |
| This round | CDecimalFormat | 1 | passed; the linkage rule of the four digit counts. The implementation is correct (see the step miscounted in §6.1, and what came with it) |
| This round | CFile | 0 | **No case was added this round. Only the path-shape table of an existing case was extended (+5 shapes)**, so the total does not move; the implementation is correct (see §6.1, the fourth time) |
| This round | CArrayList | 17 | 16 cases migrated from 18 methods of ArrayListTest, plus 1 regression written here; 17/17 passed, of which 1 was red before the change (the RemoveRange out-of-bounds read, fixed, see §5.6); **2 cases are ones where the expectation was written wrong first** (still asserting 3 elements when the tail is null, and still asserting 8 after addAll) |
| This round | CHashtable | 6 | 6/6 passed; the implementation is entirely correct, see §6. **In 1 case the order was written wrong first** (another map was taken as a key, and then things were put into that map, so the hash changed with it). After it was put back to Android's order it passed — when a map is used as a key, its hash depends on what it holds |
| This round | CLinkedHashMap | 4 | 4/4 passed; the implementation is entirely correct, see §6. **In 1 case the intent was written wrong first** (reading while walking the iterator; Java fails the same way — `afterNodeAccess` also does `++modCount`). Rewritten in Android's original order (finish the walk, then read the even entries, then take a new iterator), and it passed |

| This round | CHashMap | 9 | 9/9 passed; the implementation is entirely correct, see §6. A mutation check was also done: the old value that `HashMap::Remove`
                     hands back was changed to empty (`*prevValue` at `HashMap.cpp:501`), and the 3 cases of this round went red at once
                     — which shows that these cases really are pinned to the answer of the implementation. Then `git checkout` restored it, and it was recompiled and deployed |
| This round | CCollections | 2 | 1 case red before the change (`CreateUnmodifiableSortedMap` was an empty stub; it is now implemented, see §5.7); 1 case passed.
                     Both cases had a mutation check: the factory was changed back to `return nullptr`, and that case went red at once on
                     `ASSERT_NE(nullptr, frozen.Get())` |
| This round | CTreeMap | 1 | red before the change (`SubMap` rejected every null endpoint, including the kind the comparator accepts). Fixed. See §5.8 |
| This round | CFile | 5 | all 4 cases passed (this layer was moved line by line from java/io/UnixFileSystem.java); the 1 case written here
                     was red before the change (every `List()` leaked 4400 bytes). That malloc/free was deleted. See §5.9 |
| This round | CVector | 3 | all 3 cases passed — migrated from the self-reference of `VectorTest.test_toString`
                     (`AbstractCollection::ToString` follows Java and writes `(this Collection)`; a run actually produces it.
                     Until then `ToString` had zero coverage in the vector tests.) The other two are `[]` and an element that is null |
| This round | CStringBuilder | 5 | **5/5 red before the change** (appending or inserting a floating-point number went through `"%f"`: `sb.append(1F)` wrote
                     "1.000000", and NaN wrote "nan"). Changed to go through `StringUtils::ToString`. See §5.10.
                     Looking one level down at the same place also turned up two reds where `GetCharAt`/`GetChars` stop on NUL, answer NOERROR, and do not write the out-parameter.
                     Both were fixed along with it |
| This round | CFile | 4 | 3 cases migrated from `test_toURI`/`test_toURI2` of `FileTest` (**3/3 red before the change**:
                     `toURI()` is an empty function body. It answers NOERROR and hands nothing over). Implemented from java/io/File.java
                     (the expected value of the escaping was taken from the local JDK); the other 1 case was written here: `toURL()` must reject
                     rather than report success with an empty answer. See §5.11 for the detail |
| This round | CBitSet | 10 | 9 cases migrated from `test_toString`/`test_hashCode`/`test_getII`/ of `BitSetTest`
                     `test_flipII`/`test_and`/`test_or`/`test_xor`/`test_andNot`/`test_intersects...`/
                     `test_length`/`test_size`/`test_toByteArray`/`test_setIZ`/`test_setIIZ` (written together with the one
                     `toLongArray` place in Java). 1 case, written here, checks an interval. **Green both before and after the change** —
                     BitSet matches the JDK character for character. No defect this round. Every expected value was printed by the local JDK's
                     `java.util.BitSet`, not derived. See §6 for the detail |
| This round | CBufferedReader | 8 | migrated from `BufferedReaderTest` (the three line endings of `readLine` and the buffer boundary,
                     `mark`/`reset`, `skip`, `ready`, reading one character at a time, reading into an array). **Green both before and after
                     the change** — every expected value was printed by the local JDK's `java.io.BufferedReader`.
                     A new directory `test/libcore/como/io/bufferedreader` (there was not a single case before). See §6 for the detail |
| This round | CConcurrentLinkedQueue | 5 | **migrated from jsr166-tests** (the first time): of `ConcurrentLinkedQueueTest`,
                     `testConstructor1`/`testEmpty`/`testSize`/`testContainsAll`/`testRemoveAll`/
                     `testRetainAll`/`testNeverContainsNull`/`testIteratorRemove`. The expected values were printed by the local
                     JDK. **SEGV before the change (the process died outright)**; 17/17 after the change. See §5.13 for the detail |
| This round | CProperties | 5 | migrated from `test_stringPropertyNames_scenario1/2` of `PropertiesTest`,
                     `test_propertyNames`, `test_getProperty...Ljava_lang_String2`, `test_save...`,
                     `test_load...NPE` (the nulls at the two `test_list` places were brought along). The expected values were likewise printed by the local
                     JDK. **Green both before and after the change. No defect was caught this round** — `Enumerate`/`EnumerateStringProperties`
                     and `Save` were both moved from java/util/Properties.java. Points of the reference values: `stringPropertyNames()`
                     includes defaults and **excludes the one whose value is not a string**, while `propertyNames()` includes it; `getProperty`
                     answers an empty string, and not the fallback, for "this setting exists but it says empty"; a line starting with `!` is a comment just as one starting with `#` is;
                     `save()` writes a line with **the date at that moment** between the comment and the settings, so the case asserts only the part before and the part after |
| This round | CProperties | 5 | migrated from `test_storeToXML...`/`test_loadFromXML...` of `PropertiesTest` (before this
                     **there was not a single case**). **5/5 red before the change**: `XMLUtils::Save` and `XMLUtils::Load`
                     are both empty function bodies — `storeToXML()` answers "done" and writes not a single byte. Save is now implemented from
                     java/util/XMLUtils.java (checked character for character against the local JDK); Load was changed to reject, because
                     the tree has no XML parser. See §5.12 for the detail |
| This round | CFloat / CDouble | 2 | 1 case each (migrated from `test_toString` of `FloatTest`/`DoubleTest`): the instance
                     ToString went through `"%f"`, which is not the same answer as this coclass's own static method. Fixed.
                     The three assertions of the existing `TestToString` used to lock in `%f`. They were changed to Java's answers along with it |
| This round | CInteger / CLong / CByte / CShort / CBoolean | 14 | the **instance side** of the five boxes: 3 cases per class
                     (the whole conversion table, the exact rule of the hash, and a box of another type not equaling it). Boolean has no Number conversion, so 2 cases.
                     **Green both before and after the change. No defect was caught this round** — the same as the JDK, value by value. Every expectation was printed by the local JDK
                     (`/home/xilong/hd8t/tmp/jprobe/St14.java`). Float/Double are given as bit patterns. Seven mutation groups
                     each turned the corresponding case red (see §6.2). Six weak assertions in existing cases were also fixed. See §6.2 for the detail |
| This round | CURI | 8 | **equality and hash were entirely absent before**: `CURI` has no `Equals`/`GetHashCode`.
                     It used the `Object` ones (pointer equality plus a hash of the address), while `java.net.URI` compares
                     by value and hashes by value. This round filled them in from the Android source. Also, component by component,
                     path by path, and reference by reference, the five of component / normalize / resolve / relativize /
                     comparison were pressed into a table that matches that Android copy value by value (373 expectations in all). The reference values were not
                     given by a desktop JDK — Android disagrees with that on 21 lines, and COMO lines up with Android on every line.
                     See §6.3 for the detail |
189 cases added in total, all of them actually executed.

(This row only counts up to the moment it was written; every later round added more, and adding them one by one on top is easy to miss. **The count that holds now
is the measured one**: after `make -j16 -k` of the whole tree, `runAllTests.sh` is 223 binaries / 221 passed /
0 failed / 2 skipped / 3161 cases (it was 3156 before the 5 cases added this round). One check from this round is also recorded:
after the previous source change, the suite was run with `-s` (skip build) **without rebuilding**. `testFormatter`
therefore had one red case — a line number reported by gtest that does not match the current source is the signal of that. After a rebuild that binary is 18/18.
That one place is not a defect.)

| This round | CFile | 1 | 1 case written here, a 55-line comparison (`WhatTheSameRunOfQuestionsIsAnsweredAsItIsByJava`), the same as Java line by line; see §6.19 |

| This round | CInteger / CLong | 2 | 5 new static methods for reading as unsigned (`CompareUnsigned`/`DivideUnsigned`/`RemainderUnsigned` and two `ParseUnsigned*`), the same as Java on 49 lines, one by one; see §6.20 |

| This round | CInteger / CLong | 2 | also added `GetInteger`/`GetLong` (read a system property + Decode), the same as Java on 23 lines, one by one; see §6.21 |

## 5. Defects that have been fixed

### 5.1 `equals` of `CDouble` / `CFloat` contradicts its own `hashCode` (previous round)

`GetHashCode` is written correctly, following Java: `Math::DoubleToLongBits` /
`Math::FloatToIntegerBits` takes the bits and then folds them. But `Equals` uses `mValue == dv`,
and `CompareTo` uses `mValue == dv ? 0 : (mValue > dv ? 1 : -1)`. So:

| The two values | Java (bitwise comparison) | COMO before the fix |
|---|---|---|
| NaN and NaN | `equals` true, `compare` 0 | false, -1 |
| `0.0` and `-0.0` | `equals` false, `compare` 1 | true, 0 |
| NaN and 1.0 | `compare` 1 (NaN is the greatest) | -1 |

The first two rows **violate the equals/hashCode contract at the same time**: two NaNs have the same hash but answer not-equal,
and the two zeros have different hashes but answer equal.

Basis: `compare` in `java/lang/Double.java` (after `<` / `>` it compares
`doubleToLongBits`) and `equals`; Assert 3 and 5 of harmony-tests
`DoubleTest.test_equalsLjava_lang_Object`;
the ascending sequence given by `test_compareToLjava_lang_Double` (NaN is the greatest, and `-0.0` comes
before `0.0`). The fix: `Equals` compares bits; `CompareTo` compares magnitude first, and when that does not decide,
compares by bits. Regression: `testDouble` 12/12, `testFloat` 11/11.

### 5.2 A null key in `headMap` / `tailMap` of `CTreeMap` (earlier rounds)

See the commit message of that round.

### 5.3 The three views of `CTreeSet` dropped the map's answer (this round)

`TreeSet::HeadSet` / `TailSet` / `SubSet` hand the request straight to `TreeMap`, **and do not ask about
the ECode that comes back**:

```cpp
AutoPtr<INavigableMap> m;
mMap->SubMap(fromElement, fromInclusive, toElement, toInclusive, m);
subset = nullptr;
return CTreeSet::New(m, IID_INavigableSet, (IInterface**)&subset);
```

And the first statement of `TreeMap::SubMap/HeadMap/TailMap` is exactly "a null endpoint → reject":

```cpp
if ((nullptr == fromKey) || (nullptr == toKey)) {
    return como::core::E_NULL_POINTER_EXCEPTION;   // the inner m was never filled in
}
```

"Null" **inside the map** means "unbounded" (`m->Constructor(this, true, nullptr, ...)`
with `lo = nullptr` paired with `fromStart = true`), so a public entry has to keep it outside — this is
the boundary between an external view and the internal representation. Java draws the same line (`TreeMap.headMap(null)` throws
NullPointerException).

After the answer is dropped, `TreeSet` answers **NOERROR** and what it hands out is a `CTreeSet`, whose
`Constructor(INavigableMap* m)` is only the one statement `mMap = m;` — that is, a **TreeSet with no table
inside it**. Anything asked of it after that uses a null pointer.

The check (the new case this round, `APartOfTheSetAskedForWithOneEndMissingIsRefused`):
eight questions on a null endpoint cover both the three-argument and the four-argument forms — two each for `HeadSet/TailSet`, four for `SubSet` —
before the change the first question answered `0` (NOERROR) rather than `E_NULL_POINTER_EXCEPTION`; after the change, 19/19.

The fix: the 11 calls of the same kind in that file (including 3 layers of forwarding) were all wrapped in `FAIL_RETURN`. Of them,
**these 5, `GetIterator` / `GetDescendingIterator` / `DescendingSet` / `PollFirst` /
`PollLast`, are the same shape of code but cannot be caught** — `PollFirstEntry` always answers NOERROR,
an empty table is caught by `nullptr == entry`, and the first three can fail only on OOM. Fixing them together is right,
but do not treat each of them as evidence of its own.

### 5.4 `CTreeMap` dropped the answer of the sub-range itself (this round)

`TreeMap::NavigableSubMap::Constructor`, when both ends are given, asks which is farther:

```cpp
if (!fromStart && !toEnd) {
    if (m->Compare(lo, hi) > 0) {
        Logger::E("TreeMap::NavigableSubMap", "fromKey > toKey");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;      // it returns before a single member has been written
    }
}
```

Java's `TreeMap.SubMap` constructor draws the same line (it throws IllegalArgumentException for `"fromKey > toKey"`).
The four-argument `TreeMap::SubMap` hands the request over and **does not ask about the ECode that
comes back**:

```cpp
m->Constructor(this, false, fromKey, fromInclusive, false, toKey, toInclusive, true);
submap = (INavigableMap*)m.Get();
return NOERROR;
```

So a range whose start end is after its end end is answered NOERROR, and what is handed out is a submap that was rejected
halfway, before its members were filled in. **The sharpest comparison is: asking the same range twice gets two answers** — the two-argument
`SubMap(fromKey, toKey)` uses `FAIL_RETURN` and has long rejected it correctly; the four-argument form does not reject it.

The check (a new case this round, `testTreeMap` 26→28):

- `ARangeAskedForBackToFrontIsRefused`: the four-argument form must reject; asking the same range with the two-argument form must
  also reject (this question already passed before the change; it is the "other half" of the check, pinning that the two answers are necessarily the same). Whether either
  end is included does not save it — what is wrong is the order of the two ends, not the choice of endpoint. **The two ends being equal is not reversed** (the check
  is "greater than", not "not equal"). After the rejection the original map has not been touched, and a range whose order is correct still proceeds.
  Before the change the first question answered `0` (NOERROR). After the change, 28/28.
- `ARangeAskedForBackToFrontThroughAWindowIsRefused`: the same range is asked again through a window that is already
  open. **This case passed both before and after the change** — which says the "window" path was already right. What was missing
  was exactly the path that asks the whole map directly, and that is what shows the place where the two disagree.

Along with it: because `TreeSet::SubSet` forwards to `TreeMap::SubMap`, the layer added to TreeSet in the previous round
of `FAIL_RETURN` now passes this new answer on as well — `testTreeSet` stays 19/19.

The fix: the 4 `m->Constructor(...)` calls of the same shape in that file were all wrapped in `FAIL_RETURN`.
**An honest boundary**: only the `SubMap` one of them can be caught — `HeadMap` / `TailMap` /
`DescendingMap` pass `fromStart` or `toEnd` as true, so the "both ends nonzero" check is never
entered, and under the situations that were checked they can never reject. Fixing them together is right, but do not count each of them as evidence.

### 5.5 Whether a view holds the parent map used to depend on which piece of memory it landed on (this round)

This is the other half of that `NavigableSubMap::Constructor` in §5.4.

`headMap` / `tailMap` / `subMap` pass `true` as the last argument given to it (hold the parent map — a window
must still be able to answer after everyone else has let go); `TreeMap::DescendingMap` passes `false` (it
caches this view in the `mDescendingMap` member, and holding the parent map as well would be a cycle that cannot be left). The constructor draws
this line very clearly.

But Constructor follows the **member** `mHoldRef`:

```cpp
if (mHoldRef) {                 // the member, not the parameter holdRef
    REFCOUNT_ADD(mMap);
}
```

And **nowhere in the whole tree assigns `mHoldRef`** (`grep "mHoldRef *="` has zero hits). The same batch of
members, `mFromStart` / `mToEnd` / `mLoInclusive` / `mHiInclusive`, also have no default initial value —
they are filled only by Constructor. **Reading an uninitialized member is undefined behavior in itself.** It only happens that the nonzero value
commonly read makes a temporary view look right.

Neither of the two consequences at the time can be counted as right:

- the value read happens to be nonzero → `DescendingMap` also holds the parent map → **a cycle, and neither the map nor the view is ever
  released**; and `false` is passed exactly in order to avoid this cycle.
- the value read happens to be zero → a temporary view does not hold the parent map → as soon as the caller lets go, the window points at a place that has already been
  released.

The fix: add one statement `mHoldRef = holdRef;` in Constructor, so that "whether to hold" goes back to the caller
— the only one who knows.

**The boundary of the evidence (it has to be said clearly)**: this place **has no before-red / after-green comparison**. The case added this round,
`AViewKeepsTheMapItLooksOnAlive` (let go of the owner, use only the window, then ask the window for its size), **passed both before and
after the change** — which says that on this machine that piece of leftover memory happened to read as nonzero, and the temporary view was accidentally right. So this
case **cannot be counted as red evidence for this fix**. What it guards is the contract: a window can answer, and that must not depend on which piece of memory it
lands on. The half that can actually be measured (the leak caused by the `DescendingMap` cycle) cannot be measured in this release tree
— the suite sets `detect_leaks=0`, LeakSanitizer does not run, and there is no other way to ask "was it
released or not". So this place is fixed as "an uninitialized member was read, and the previous correctness was a coincidence", and it is not dressed up as evidence.

### 5.6 `ArrayList::RemoveRange` moves one element too many, and checks neither end (this round)

`ArrayList::RemoveRange(fromIndex, toIndex)` originally had only the one check `toIndex < fromIndex`,
and then:

```cpp
Integer numMoved = mSize - toIndex;
for (Integer i = 0; i <= numMoved; i++) {           // <= : one step too far
    mElementData.Set(fromIndex + i, mElementData[toIndex + i]);
}
```

The step `i == numMoved` reads `mElementData[toIndex + numMoved]` =
`mElementData[mSize]` — **the one after the last element**. What it writes,
`fromIndex + numMoved`, is exactly equal to `newSize`. That is:

- Every time a range is cleared, it **reads one element outside the array**. The fallback added to `Array<T>::operator[]` in the previous round
  keeps it from reading someone else's memory (it answers `Nowhere<T>()` and logs one ERROR line), so
  the result happens to be right: the extra position written is immediately covered by the loop that "clears the tail to null".
- On an empty range (`from == to`), `newSize == mSize`, and that step writes at **index mSize** —
  `Set` stops it the same way, and again it is only an ERROR line logged.
- The two arguments `fromIndex < 0` and `toIndex > mSize` are not checked at all: `numMoved` is computed as
  negative or too large, and the direction of the out-of-range access reverses with it.

**How it is reached**: `RemoveRange` is protected in COMO. It is not on the
`IArrayList`/`IList` contract, so the two Android cases (`test_removeRange` and
`test_removeRangeII`) cannot be migrated. But `AbstractList::Clear()` is
`RemoveRange(0, size)`, and `ArrayList::Sublist` hands that to the parent list — so
`list->SubList(2, 5)->Clear()` reaches here. This round therefore wrote a case of its own,
`AWindowThatIsEmptiedTakesOutOnlyWhatItCovers` (it was not migrated in):

- Before the fix: this case **asserts all green**, but stderr has one extra line,
  `ERROR Array<T>::operator[]]: E_ILLEGAL_ARGUMENT_EXCEPTION, index: 10` —
  ten elements, and it asks for the tenth. That is exactly the extra step.
- After the fix: the same case is still all green, and that ERROR line is gone (`grep -c` goes from 1 to 0).

**The fix** (`ArrayList.cpp`): add the two endpoint checks `fromIndex < 0` / `toIndex > mSize`
(the same use as `Add`/`Get`/`Set`/`SubList` in the same file), and change the loop to `i < numMoved`
— Java also moves `numMoved` elements (`System.arraycopy(elementData, toIndex,
elementData, fromIndex, numMoved)`).

**Two more places with the same root cause** (both are "what the one below said was dropped"):

- `ArrayList::Sublist::RemoveRange`: it calls `mParent->RemoveRange(...)` and **does not ask about the ECode that
  comes back**, and then subtracts from its own `mSize` anyway — the same mistake as the TreeSet place in §5.3.
  Changed to `FAIL_RETURN`.
- `AbstractList::Sublist::RemoveRange` (`AbstractList.cpp:669`; linked lists and others take this path):
  it likewise drops the answer of `mL->RemoveRange(...)`. Changed to `FAIL_RETURN`.
- `Vector::RemoveRange` (a guard filled in along the way; it was not found by a test this round): originally it checked none of the three conditions.
  The `while (mElementCount != newElementCount)` at its end walks **by the count it computed
  itself**. Once the range goes past the last element, that count is never reached — it just keeps counting down.
  Such an argument cannot be reached from a public interface now (a range given by a window is always inside the bounds). This one is a guard. It is not
  a fix of a bug that can be reproduced.

### 5.7 `Collections::CreateUnmodifiableSortedMap` is a stub that returns null (this round)

`libcore/inc/como/util/Collections.h` originally said:

```cpp
static AutoPtr<ISortedMap> CreateUnmodifiableSortedMap(
    /* [in] */ ISortedMap* m) {
    return nullptr;
}
```

Ask it for a sorted map that "cannot be changed", and it **gives nothing**, and pretends the question was asked — there is no ECode
to check. What the caller receives is an empty `AutoPtr`. It is what `Charset::AvailableCharsets()`
(`Charset.cpp:527`) uses. That path reaches `map = ISortedMap::Probe(result)` and gets null.
(`AvailableCharsets` is not called from anywhere else at the moment, so this is a **latent** defect, not one being hit now.)

**How it is reached**: Android's `test_unmodifiableSortedMapLjava_util_SortedMap`
asks exactly this. This round migrated it (`ASortedMapThatIsAskedAboutItCannotBeChanged`).
The first statement, `ASSERT_NE(nullptr, frozen.Get())`, was red. Mutation check: change the factory back to
`return nullptr`, and this case is red on that same statement; change the implementation back, and it is green.

**The fix**: following the shape of `UnmodifiableSet`/`UnmodifiableList`, add
`Collections::UnmodifiableSortedMap` (`Collections.h`/`Collections.cpp`).
Read questions are all forwarded to the map underneath. Write questions (`Put`/`PutAll`/`PutIfAbsent`/`Remove`/`Clear`)
all answer `E_UNSUPPORTED_OPERATION_EXCEPTION`. Its `keySet`/`entrySet` become collections that cannot be changed,
`values` becomes a collection that cannot be changed, and `SubMap`/`HeadMap`/`TailMap` are wrapped in another layer of the same kind.

**One incompleteness fixed along the way**: `UnmodifiableCollection` originally had no `Equals`/`GetHashCode`
(only `UnmodifiableSet`/`UnmodifiableList` had their own), so it was an abstract class and **could not stand
on its own** — when the `values` view needed to wrap it, `new` could not produce it. Those two forwarding methods were added (both forward to the
collection underneath), in the same shape as `UnmodifiableSet`.

### 5.8 A window of `TreeMap` rejects every null endpoint, including the kind the comparator recognizes as "null" (this round)

**How it is reached**: Android's `test_subMap_NullTolerableComparator` — give the TreeMap
a comparator that **recognizes a null key** (Android's `MockComparatorNullTolerable`: null sorts before everything),
put in a pair whose key is null, then open a window whose endpoint is null. On the Java side this can be done:
the `subMap` of `java/util/TreeMap.java` hands the endpoint to the constructor of `NavigableSubMap`, and inside that is
`compare(lo, hi)` — **whether it can be compared is for the comparator to say** (`headMap`/`tailMap` are
`typeCheck`, which is likewise `compare(x, x)`). COMO originally wrote, as the first statement of the six public entries (two forms of `SubMap`,
two of `HeadMap`, two of `TailMap`), "a null endpoint → E_NULL_POINTER_EXCEPTION",
without asking the comparator.

**This is not only different from Java. It is inconsistent inside COMO itself**: what `TreeMap::Put` does with a null key is exactly
"leave it to the comparator to decide" (on an empty tree it calls `compare(k, k)` once; on a non-empty tree it compares all the way down). So this
comparator **can put in** a pair whose key is null, but cannot open a window whose endpoint is null.

**The fix**: the condition of the six entries changed from "the endpoint is null" to "**there is no comparator** and the endpoint is null" — with no comparator
there is really nothing that can be compared, and it still rejects (this half is guarded by the second half of the new case: a naturally ordered `SubMap`/
`HeadMap`/`TailMap` asked about a null endpoint still answers `E_NULL_POINTER_EXCEPTION`). With a comparator, let the comparator decide.
If it rejects, the `Compare` inside `Constructor` passes that answer out.

**Fixed together, same shape (7 places)**: `Get`/`ContainsKey`/`Put`/ of `NavigableSubMap`
`Remove` and its `EntrySetView::Contains`/`Remove` were also hard-coded to reject a null key, for the same reason,
and were likewise changed to "reject only when there is no comparator" — otherwise the window can be opened, and asking it for this key is rejected again (this is exactly the second red
the case this round hit first: `window->Get(nullptr)` answers `E_NULL_POINTER_EXCEPTION`).

**One place fixed along the way (no red/green comparison; recorded as it is)**: `Integer cmp` in `TreeMap::Compare` has no
initial value. When the comparator or `CompareTo` rejects, it returns whatever is on the stack, and the direction the tree takes is decided by that number.
Changed to `Integer cmp = 0`. There is no corresponding red evidence: a rejected comparison has no observable answer to begin with.

**Evidence**: before the change the new case was red on `ASSERT_NE(nullptr, window.Get())` (`SubMap` answered
`E_NULL_POINTER_EXCEPTION`). After the six entries were fixed it was red again on `Get(nullptr)` (the four places on the submap).
After both places were fixed, 34/34 passed (none of the existing 33 cases was touched).

### 5.9 Every listing in `File` took a buffer that nobody used and nobody returned (this round)

`UnixFileSystem::List0` (`libcore/src/como/io/UnixFileSystem.cpp`) used to be written like this:

```cpp
struct dirent64* ptr = (struct dirent64*)malloc(sizeof(struct dirent64) + (PATH_MAX + 1));
if (nullptr == ptr) { closedir(dir); ... return E_OUT_OF_MEMORY_ERROR; }
...
while (nullptr != (ptr = readdir64(dir))) { ... }
closedir(dir);
free(ptr);
```

Three things come together:

1. **What `readdir64` answers is a pointer to its own place**, not a buffer handed to it to fill. The statement
   `ptr = readdir64(dir)` **overwrites** the address that malloc returned — nobody ever read that buffer, from start to end.
2. When the loop exits, `ptr` is necessarily `nullptr`, so the `free(ptr)` at the end is `free(NULL)` — nobody
   noticed the memory that could no longer be got back.
3. So every listing question drops one block of `sizeof(dirent64) + PATH_MAX + 1` = **4400 bytes**.

**The fix**: delete that malloc/free entirely. `ptr` is left only for the loop itself to receive the answer of `readdir64`.
(This is the only use of `readdir64` in COMO. It was confirmed that no other place has the same shape.)

**Why nobody found it before**: 4400 bytes at a time is invisible if the process does not live long; the suite runs with `detect_leaks=0`;
and this memory is neither used after a free (`free` is of NULL) nor has any other observable symptom — it only
grows slowly.

**Evidence (red/green comparison)**: no honesty tool, a direct measurement. `testFile`'s
`AskingAgainAndAgainDoesNotTakeMoreRoomEachTime` first asks 200 times as a warmup on an empty directory,
measures once with `mallinfo2().uordblks`, asks 1000 times, and measures again. **Before the change: it grew by 4 400 000 bytes**
(4400 each time, exactly that block). After the change the same case passes (threshold 200 KB). This case was written here. It was not
migrated from Android — Android has no way to measure this kind of thing.

**Checked this round, and the implementation is correct (this layer was moved line by line from Java)**: `normalize` (repeated separators folded into one,
a trailing slash removed except for a lone "/"), `prefixLength`, `resolve` (including the `child == "/"` one and
the `parent == "/"` one), `getDefaultParent`, the **odd empty-parent case** in `File(File,String)` (an empty
`File` used as parent takes `getDefaultParent()`, which is not the same path as `File("", child)` taking `normalize(child)`),
`hashCode`'s `path.hashCode() ^ 1234321`.

### 5.10 A floating-point number is no longer that number once it enters a StringBuilder (this round, the same fault in four places)

`Append(Float)` / `Append(Double)` / of `libcore/src/como/core/AbstractStringBuilder.cpp`
`Insert(offset, Float)` / `Insert(offset, Double)`, four places, plus the **instance** `ToString` of each of `CFloat.cpp` and
`CDouble.cpp`, six places in all, all written as `ToString`:

```cpp
str = String::Format("%f", f);
```

What Java wants here is not `%f`. It is `Float.toString` / `Double.toString`:

- `sb.append(1F)` should be `"1.0"`. What was written was `"1.000000"`;
- NaN should be `"NaN"`. What was written was `"nan"`;
- infinity should be `"Infinity"` / `"-Infinity"`. What was written was `"inf"` / `"-inf"`.

This is not a small matter of "the format differs" — `sb.append(f)` and `"" + f` answer the same thing in Java.
That is a fixed contract. `StringBuilder` itself answers Java this way
(`java/lang/AbstractStringBuilder.java`: `append(float)` hands the value to `Float.toString`),
and so does `String.valueOf(1F)`. What Android's `StringBuilderTest.test_appendF` asserts is exactly
`"NaN"` and `"Infinity"`.

**The fix**: all six places now go through `StringUtils::ToString(f)` — it calls
`RealToString::FloatToString` / `DoubleToString`, which is the copy moved from Java's
`FloatingDecimal` (NaN and positive/negative Infinity are branches of their own inside it).

**Why the two places in CFloat / CDouble are certainly wrong**: in the same file, `CFloat::ToString(Float, String&)`
(**static**) answers `StringUtils::ToString(value)`, while the instance one, 250 lines away, uses
`%f` on its own. In `java/lang/Float.java` the two are two faces of the same method — `toString()` calls
`toString(value)`. So it can be judged without citing Java: these two coclasses are inconsistent with themselves.

**Red/green comparison**:

| Target | Before the change | After the change |
|---|---|---|
| `testStringBuilder`, 4 new cases | **4/4 red**, 28 assertions ("1.0" vs "1.000000", "NaN" vs "nan") | passed |
| `testFloat`, 1 new case (migrated from `FloatTest.test_toString`) | red | passed. "12.90898" / "1.7014118E38" / "1.0E19" / "1.0E-36" / "1.0E-38" are all right |
| `testDouble`, 1 new case | red | passed |
| the existing `FloatTest.TestToString` / `DoubleTest.TestToString` | they locked in `%f` | see below |

**An existing test was changed (this has to be disclosed)**: the three assertions of `TestToString` in `test/libcore/como/core/float/main.cpp` and
`double/main.cpp` of `TestToString` originally asserted `"1.500000"`,
`"-2.250000"`, and `"0.000000"` — what they guarded was that `%f`. They were changed to Java's answers,
`"1.5"`, `"-2.25"`, and `"0.0"`, and the reason is written here.

**Two more fixes along the way (seen while looking down at the same place)**: the walk condition of `GetCharAt` and `GetChars`
is `while ((p < end) && *p)`, which treats NUL as the end of the text (`mValue` is a malloc block that is never
terminated with NUL). So after `sb.SetLength(6)`, asking for the 6th character:

- Before the change: `GetCharAt(5, c)` stops the walk at NUL, **answers NOERROR, and writes not a single character into `c`**
  (measured: what the caller gets back is the sentinel value it wrote in itself). `GetChars(0, 6, dst, 0)`
  likewise answers NOERROR and writes not a single character into `dst[5]`.
- After the change: it walks every byte of `mByteCount` (the existing check
  `(0 == byteSize) || (p + byteSize > end)`), and `GetCharInternal` reads NUL as a
  one-byte character, so these two now answer `U'\0'` — the same as Java.

Why **a NUL cannot come out of here** is a different matter. See §8, item 3.


### 5.11 `toURI()` and `toURL()` of `File` report "done" and hand nothing over (this round)

The bodies of these two methods in `libcore/src/como/io/File.cpp` are empty:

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

That is: **it answers NOERROR, and writes not a single character into the out-parameter**. The `AutoPtr` in the caller's hand is still
the empty value it had, and it is told the thing is done — this is exactly the class this project keeps fixing: "done" and
"handed nothing over" are the same answer, and the caller has no way to tell them apart.

**`toURI()` is fixed**, following the writing of `java/io/File.java`: take the absolute path (`.` and
`..` in the path are not collapsed, and it does not ask whether the path exists), separators become `/`, a directory gets a `/` appended at the end,
then each character that cannot stand is written, UTF-8 byte by byte, as `%XX`. **The expected values were not guessed**. They were printed by
JDK 17's `java.io.File.toURI()` on this machine:

| What was asked | What the JDK answered |
|---|---|
| a directory `/home/xilong/hd8t/tmp/uriprobe` | `file:/home/xilong/hd8t/tmp/uriprobe/` |
| a file whose name contains `%` and a space | `file:/.../te%25%20st.tst` |
| `.` and `..` in the path | kept as they are: `file:/.../a/b/c/../d/e/./f` |
| `a:b@c;d=e&f+g,h$i!j'k(l)m*n~o` | not a single character escaped |
| `x[y]z{q}|w^s`v"u<t>u#r?s` | all of it escaped: `x%5By%5Dz%7Bq%7D%7Cw%5Es%60v%22u%3Ct%3Eu%23r%3Fs` |

That is: letters, digits, and `-._~!$&'()*+,;=:@/` are written as they are. The rest (space, `%`, the other punctuation,
every non-ASCII) is written as bytes. One more note: `Slashify` had long been written in the same file and nobody ever
called it — it was written for this.

**`toURL()` cannot be fixed**: COMO has no coclass that serves `IURL`
(`como/net/IURL.cdl` itself says those methods need `IURLConnection` and
`URLStreamHandler`, and neither exists), so there is nothing to hand over. It was changed to **reject** —
it answers `E_UNSUPPORTED_OPERATION_EXCEPTION`, instead of continuing to answer done with nothing.

**Red/green comparison**:

| Target | Before the change | After the change |
|---|---|---|
| 3 migrated cases (`test_toURI`, `test_toURI2`, escaping) | **3/3 red**: all `(nothing was handed over)` | passed |
| 1 case written here (`toURL` must reject rather than hand nothing over) | — | passed. It guards "do not answer done with nothing again" |


### 5.12 `storeToXML()` reports "done" and writes not a single byte (fixed)

The bodies of both methods in `libcore/src/como/util/XMLUtils.cpp` are empty:

```cpp
ECode XMLUtils::Load(...)  { return NOERROR; }
ECode XMLUtils::Save(...)  { return NOERROR; }
```

So `Properties::storeToXML()` answers NOERROR and **writes not a single byte**. The caller gets an empty stream and
thinks it was written. `loadFromXML()` is the other way around: feed it something that is not XML, and it still answers NOERROR,
reads nothing, and the caller thinks it was read. It is the same disease as the previous batch's `File::ToURI`/`ToURL` (§5.11).

**The fix**: `Save` is written following java/util/XMLUtils.java. `Load` is changed to reject
(`E_UNSUPPORTED_OPERATION_EXCEPTION`) — reading XML needs a parser, and the COMO tree does not have one
(there is no expat under `external/`, and no other way to read XML). If it cannot hand something over, it should say so,
instead of answering done with nothing.

**The expected values were printed by the local JDK, not guessed** (`java.util.Properties.storeToXML`):

- the first three lines are fixed: `<?xml version="1.0" encoding="UTF-8"?>` / `<!DOCTYPE properties SYSTEM
  "http://java.sun.com/dtd/properties.dtd">` / `<properties>`;
- **if no comment is written, there is no `<comment>` element** — giving `null` or an empty string is the same. Only giving "hi" produces
  `<comment>hi</comment>`;
- `<`, `>`, and `&` are written as entities in comments, keys, and values; **`"` is written as `&quot;` in a key (the key stands in an attribute),
  and is left as it is in a value**; the apostrophe is left alone on both sides;
- newline, tab, and carriage return are **written as the character itself**, not as an entity such as `&#xa;`;
- only this table's own entries are written (defaults are not). Both keys and values have to be strings.

**5/5 red before the change**, 26/26 after (including the existing 21 cases). The `test_loadFromXML` half cannot be migrated,
It is written into §7.

### 5.13 Constructing a ConcurrentLinkedQueue from a null collection crashes the process (fixed)

`ConcurrentLinkedQueue::Constructor(ICollection* c)` (`libcore/src/como/util/concurrent/
ConcurrentLinkedQueue.cpp:87`) **does not check whether `c` is null**. The `FOR_EACH(... , c)` that follows immediately, on a null
pointer, calls `GetIterator` → SEGV, and the whole test process dies. java/util/concurrent/
ConcurrentLinkedQueue.java answers `NullPointerException` there.

The fix: add a null check at the start of the constructor, answering `como::core::E_NULL_POINTER_EXCEPTION`.

**Evidence**: the new case `NothingWhereAGatheringIsWantedIsRefused` was rc=139 (Segmentation fault) before the change.
After the change it passes together with the other 4 cases. The whole binary is 17/17 (the existing 12 + 5 this round). In the same case, the other four,
`AddAll(nullptr)`/`ContainsAll(nullptr)`/`RemoveAll(nullptr)`/`RetainAll(nullptr)`, answered NPE correctly both before and after the change —
only the constructor crashed.

**JDK reference values taken in the same batch (to be used again when writing tests)**: `contains(null)` and `remove(null)` answer **false,
and do not throw** (the queue never holds null; asking "is it null" and handing null over are not the same thing); while `addAll(null)`,
`containsAll(null)`, `toArray(null)`, and a constructor given null are all NPE; `toArray(an array that is exactly large enough)` fills
the same one, `toArray(too small)` opens another, `toArray(too large)` fills the same one and nulls the slot at size — this last family
cannot be migrated, because COMO has no `ToArray(a)` overload (§7, item 12).

### 5.14 The evaluation order of the two halves of `Random::NextDouble` was not fixed (fixed)

`libcore/src/como/util/Random.cpp` used to say
`(((Long)(Next(26)) << 27) + Next(27)) * DOUBLE_UNIT`. Each of these two `Next` calls pushes the seed one step forward,
and C++ **does not specify** "which of the two calls on the two sides of a `+` happens first". If the compiler does the right-hand one first, what comes out is
another sequence of numbers — neither the sequence of this seed nor the sequence of any seed, and nothing visible from the outside says where it is wrong:
the numbers still fall in [0,1), and the distribution is still uniform. The JDK's `nextDouble()` is left then right, fixed.

The fix: take each half once. Finish this half, then take the next half.

Along with the same place: the `bound <= 0` branch of `NextInteger` used to, before answering `E_ILLEGAL_ARGUMENT_EXCEPTION`,
first call `Logger::E("Random", "bound must be positive")`. This is a boundary the caller asked about wrongly, already answered with an ECode,
and it should not also be written as an error log of "something went wrong inside" (the same class as the LinkedList/Vector noted in §8.2);
the log was removed. The answer is unchanged.

**Evidence**: among the 13 cases this round, one whole case is "the numbers one seed answers are exactly the ones the JDK answers for it"
(seeds 0 / 1 / -1 / 123456789, six each), and double/float/long/gaussian/bytes/bounded integers
were all compared value by value. These 13 cases passed both before and after the change — that is, **this place has not gone wrong yet**.
What was fixed is "what keeps it from going wrong", not "it has already gone wrong". Stated as it is, not overstated.

### 5.15 `StringTokenizer::NextToken` does not reject a null delimiter set (fixed)

When `delimiters` is null, `nextToken(String delim)` of java/util/StringTokenizer.java,
on the next walk of the string, asks this null delimiter set "do you contain this character". That is where `NullPointerException` comes from
(JDK 17 writes it plainly at the start of `skipDelimiters`: `if (delimiters == null) throw new
NullPointerException()`; measured on this machine, `nextToken(null)`, `hasMoreTokens()`, `hasMoreElements()`,
`nextElement()` all NPE when the delimiter set is null).

COMO's `NextToken(delim, token)` originally **did not check**. It went straight on with `mDelimiters = delim`. So no
character counted as a delimiter → the whole remaining string was handed over as one piece, the walk swallowed it in one gulp, and what the caller got was
`NOERROR` plus a piece that looked quite proper. The constructor of the same class does reject a null delimiter set
(`Constructor` has `if (str.IsNull() || delim.IsNull()) return E_NULL_POINTER_EXCEPTION;`),
and only this one place looked the other way.

The fix: check `delim.IsNull()` once at the start, answer `como::core::E_NULL_POINTER_EXCEPTION`, and **check before assigning** —
the walk does not move, and the original delimiter set is still there.

**Evidence**: in `TheMarksMayBeStatedAgainInTheMiddleOfTheWalk`,
`EXPECT_EQ(E_NULL_POINTER_EXCEPTION, tokenizer->NextToken(String(), token))` was, before the change,
`Which is: 0` (it answered NOERROR), and `token` was written as `"This is a test String"` (the whole string). Asking further
there was no piece left. After the change it answers NPE, `token` is still the original sentence, and the walk is still at the front.

**One difference from the JDK (recorded, not smoothed over)**: Android's four `*_NPE`
(`test_hasMoreElements_NPE` and the others) are "construct it first with a null delimiter set, and it is rejected only when the string is walked".
The JDK is exactly like that. COMO's constructor rejected it at that moment, so those four have no "later" at which to reject — the test asserts the rejection at
the moment it really happens (when it is constructed), and the difference is written in the comment above the case.


### 5.16 `MessageFormat::GetHashCode` does not answer the number Java answers (fixed)

`hashCode()` of java.text.MessageFormat is `pattern.hashCode()`, and the pattern is
"the text left after the placeholders are taken out" — so the hashes of `{0}` and `{1}` are both 0, `noargs` is
-1040247266, and `a''b` is 94524 (see the table printed by the reference oracle in §6.4).

COMO used to write `hash = mPattern.GetHashCode();`, and COMO's `String::GetHashCode()`
is a 64-bit BKDR that **does not wrap at 32 bits**: the same `noargs` answers 3254720030, which is not the same number as Java's
-1040247266 (the low 32 bits do not match either). Any hash table that looks up a MessageFormat by the Java hash
finds nothing.

The fix: the file-static `HashAsJavaDoesOf(text)` computes it the way Java's `31*h + c` does, the whole way as
`unsigned` (wrap of a signed integer is undefined in C++; overflow of a Java int is defined), and at the end it is converted to
that signed int of Java. A non-BMP character counts as two code units, the way Java's surrogate pair does.

**Evidence**: the seven lines of `TheNumberOfAWorkingIsTheOneTheJavaOneAnswers` — before the change, `noargs`
expected -1040247266 and got 3254720030. After the change the seven lines match character by character. Mutation: change
`hash = HashAsJavaDoesOf(mPattern)` back to `hash = mPattern.GetHashCode()`, and the case goes red at once.


### 5.17 `UUID::FromString` reads far less than half of the text Java reads (fixed)

`fromString` of java.util.UUID is "split on dashes into five segments, and read each segment as a hexadecimal number": a segment **has no width
requirement**. A bit shorter or a bit longer is still read, and a segment long enough to spill into the previous one is still read (`384000008-cf0-11bd-b23e-10b96e4ef00d`
has a nine-digit first segment, so the highest bits overflow out of the first half. Written back it is
`84000008-0cf0-11bd-b23e-10b96e4ef00d`). A trailing empty segment does not count, by the rule of `String.split`, so
`0-0-0-0-0-` and `0-0-0-0-0` are the same. What it rejects is two things: **it cannot be split into five segments**, and **some segment is not
a number** — an empty segment, a sign or a leading 0x of its own, and a width too large for a Long to hold
(`ffffffffffffffff-0-0-0-0`).

COMO originally recognized only the 8-4-4-4-12 form, exactly 36 characters. Everything else was
`E_ILLEGAL_ARGUMENT_EXCEPTION`. Harmony's `test_fromString_LString_Exception` writes plainly that
`UUID.fromString("0-0-0-0-0")` **is allowed** (it uses this sentence as the precondition of the following lines), and here it was rejected;
the existing `TestFromStringOfInvalidForms` also asserted this shape as "an invalid spelling".

The fix: `Parse` first splits on dashes and does not count a trailing empty segment. If the segment count is not 5, it rejects. Each segment, character by character,
uses `Character::Digit(c, 16)` (Java's `Long.parseLong` also recognizes Unicode digits, so a fullwidth
`０` still counts as 0). An empty segment is rejected. "Shifting four more bits would exceed a Long" is rejected. When assembling, no mask is applied. A wider segment is pushed into the previous one the way Java
does. One more sentence: if the text itself is absent (`String()`), it answers `E_NULL_POINTER_EXCEPTION`
(Java answers NullPointerException. Originally it fell onto the "the length is not 36" path).

**Evidence**: 36 texts in `WhatATextIsReadAsIsWhatTheJavaOneReadsItAs` — before the change the first one,
`0-0-0-0-0`, answered `E_ILLEGAL_ARGUMENT_EXCEPTION` (Java accepts it and writes it back as
`00000000-0000-0000-0000-000000000000`). After the change the 36 lines match the Android copy one by one.


### 5.18 `Vector::AddAll` did not record the change it made into the count (fixed)

Java's `Vector.addAll(Collection)` does `modCount++` as soon as it enters (Android's
`libcore/ojluni/src/main/java/java/util/Vector.java:882`). COMO's copy missed it: after a collection is appended to the end of the line,
a window opened earlier on this line (`subList`) does not know the line has changed. Where Java answers
ConcurrentModificationException, this still hands over what is in the window.

The fix: add one `mModCount++` at the start of `AddAll(ICollection*, Boolean*)`. The indexed one,
`AddAll(Integer, ICollection*, Boolean*)`, already had it.

**Evidence**: 19 changes in `WhatBreaksTheWindowOnTheLine` — even `trimToSize` and
`ensureCapacity`, which only ask about room, break the window (these two also `modCount++` in Java's `Vector`). Before the change only
`addAll` did not break it.

### 5.19 Asking an already invalidated window for its text crashed the whole process (fixed)

What `Vector::SubList` hands back is a layer wrapped outside by `Collections::CreateSynchronizedList`. Ask this layer for
its text: `SynchronizedCollection::ToString` writes `desc = Object::ToString(mC);` — and
`Object::ToString(IInterface*)` (`como/runtime/util/comoobj.cpp:372`) **throws away the callee's return code**,
and only hands the string back. One layer further in, `AbstractCollection::ToString` uses
`if (it->HasNext(hasNext), !hasNext)`, the comma form: the success or failure of the call is thrown away, and only that Boolean, which was never given an initial value, is looked at;
and `GetIterator` fails at this moment because the modification count does not match, leaving the iterator at nullptr, so the next line
asks `HasNext` of a nullptr — **segmentation fault**. On the Java side, `AbstractCollection.toString()` throws
ConcurrentModificationException all the way out, and the window's `toString()` hands it back to the one who asked.

Two fixes: `AbstractCollection::ToString` listens, one by one, to what `GetIterator` / `HasNext` / `Next` say.
As soon as it hears something other than NOERROR, it hands that sentence back as it is, and writes not a single character. `SynchronizedCollection::ToString`
forwards the return code of the one behind it, and falls back to the old writing only when the one behind it is not an object at all.

**Evidence**: `WhatBreaksTheWindowOnTheLine` really crashed before the change (`rc=139`, a core was dumped). After the change, 26/26.
In the seven mutation groups, putting either of these two places back by itself also crashed both times — both places have to be there. Missing one, it still crashes.

### 5.20 The two ends of a window written backwards, and searching from before the front: these two do not answer the Java family (fixed)

- `subList(from, to)` with from > to: Java's `AbstractList.subListRangeCheck` answers
  **IllegalArgumentException** ("fromIndex(x) > toIndex(y)"). COMO answered
  `E_INDEX_OUT_OF_BOUNDS_EXCEPTION` all the way. Changed so that `Vector::SubList`, when both ends are themselves positions,
  (from is not less than 0, to is not greater than the current length) and from > to, answers `E_ILLEGAL_ARGUMENT_EXCEPTION`;
  the two kinds where an end is not a position (from < 0, to > length) still answer out of bounds — the same order as Java's checks.
- `indexOf(o, fromIndex)` with fromIndex < 0: Java goes out of bounds on `elementData[i]`, and answers
  **ArrayIndexOutOfBoundsException**, and **answers it whether or not there is anything on the line** (an empty vector answers too, because
  the `i < elementCount` side is looked at first). COMO answered `E_INDEX_OUT_OF_BOUNDS_EXCEPTION`. Changed to
  `E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION`.

Two existing assertions were changed, both recorded in §6.6: `SubList(3, 2)` in `TestASubListIsAViewOfTheList`,
and `IndexOf(BoxInt(0), -1, index)` in `TestAnElementIsFoundFromAPlaceTheCallerStates`.


### 5.21 A number that is not a number was written as the last segment instead of the first (fixed)

What `format(double)` looks for is "which limit the number has not reached". Java writes
`if (!(number >= choiceLimits[i])) break;` (the comment in the Android source says, in its own words: *same as
number < choiceLimits, except catchs NaN*). COMO wrote `number < mChoiceLimits[i]`.
For a number that is not a number, both questions answer "no", but **a different question gives the opposite result**: Java considers that it has not reached the first
limit (so it takes the first segment). COMO considered that it had reached every one (so it takes the last segment).

The fix: write it as that Java sentence. `0#none|1#one|2#many` answers `none`. Before the change it answered `many`.

**Evidence**: the first number of every pattern in `WhatANumberWithAPointInItIsWrittenAs` (that is, the one
that is not a number) all took the last segment before the change.

### 5.22 The infinity that is smaller than nothing could neither be read in nor written out (fixed)

In the text of `ChoiceFormat`, the character U+221E (the "infinity" Java writes) and the one with a minus in front of it have a dedicated place: `applyPattern` recognizes these two
spellings (Android source, lines 209 to 215), and `toPattern` writes these two when it meets `POSITIVE_INFINITY` /
`NEGATIVE_INFINITY` (lines 283 to 285). COMO wrote both sides, but **the negative one was wrong by one character**:

    String::ValueOf(-0x221E)

`String::ValueOf` takes a character (one code point), and `-0x221E` is **-8734**, which is not any code point.
So `applyPattern` does not recognize the infinity with a minus, falls back to `ParseDouble` to read that character with a minus, and fails too, and the whole pattern is rejected;
the infinity with a minus that `toPattern` writes is not it either.

The fix: both places became `String("-") + String::ValueOf((Char)0x221E)`.
A pattern that starts with a minus plus U+221E (`-\u221E#ninf|0#zero`) can now be read in and written out, character by character the same as Java.

**Noted along the way (not investigated, not fixed)**: after changing this place back to the old writing, `testChoiceFormat` is not red. It is a
**segmentation fault** (rc=139) — when `String::ValueOf` is given a character that is not a code point, it takes the process with it.
The entry is public (`String::ValueOf(Char)`). Anyone who passes in a negative or out-of-range Char hits it.
It is worth a separate look.

### 5.23 The hash of a working does not answer the number Java answers (fixed)

Java's `ChoiceFormat.hashCode()` is "how many limits there are, xor-ed with the hash of the last segment of text itself",
and the hash of the text itself is Java's `31*h + code unit`, wrapping as an int. COMO's statement
`hash ^= mChoiceFormats[last].GetHashCode()` calls this library's `String::GetHashCode()`,
which is a 64-bit BKDR that does not wrap at 32 bits — the same family of mistake as `MessageFormat` in §5.16.

The fix is the same as §5.16: a file-static `HashAsJavaDoesOf(text)`, computed as unsigned and then converted back to Java's
signed int. A non-BMP character counts as two code units, the surrogate pair.

### 5.24 When a name or a value is not a string, neither writing it out nor listing it rejects (fixed, three places)

Java's `store()` / `save()` / `list()` say plainly: if any name or any value in the table is not a `String`,
answer `ClassCastException` for the whole table (`store0` has `String val = (String)vo`, and `list` has
`String key = e.nextElement()`). All three places in COMO take the value with `ICharSequence::Probe`: an
`Integer` does not have that face, `CoreUtils::Unbox(nullptr)` hands back an empty string, and the line written out is
`a=` — a line that can be read, but not the value this table said, and what the caller gets is NOERROR.

The fix: `Store0` and the two `List`s ask `IString::Probe` before writing or listing a pair (the same question as the existing
`EnumerateStringProperties`). If they cannot get it, they answer `como::core::E_CLASS_CAST_EXCEPTION`,
and write not one more byte.

**Another place in the same family**: `SetProperty(key, value)` accepted a call whose "value is not there" (Java's
`Hashtable.put` answers `NullPointerException` for a null value), and still boxed it as an empty string and stored it — what was stored
was a value that could never again be asked whether it was originally "none". Now, if either the name or the value is not there, it answers
`como::core::E_NULL_POINTER_EXCEPTION`.

Comparison before the change (the same machine, the new cases): `Properties.cpp` was swapped for the HEAD version and libcore rebuilt.
6 of 13 cases were red — in `WhatStoreWritesOutToAWriter` / `ToAStream` and `WhatSaveWritesOut`, the line
"a value is the number 7" (expected `ClassCastException`, before the change ec=NOERROR),
`setProperty("a", nothing at all)` in `WhatSettingAPairAnswersWith` (expected
`NullPointerException`, before the change ec=NOERROR), and the two listing lines. After the change, 44/44.

### 5.25 The switch that tells it to flush itself was never asked on the path that writes text (fixed)

`autoFlush` of `PrintStream` only governs the two byte paths: `Write(Integer)` flushes only when it sees the newline byte,
`Write(Array<Byte>, off, size)` flushes every time. The path that writes text — `print`, `println`, `append`,
that is `WriteString` / `WriteChars` / `WriteChar` / `NewLine` — goes through the writer string `mTextOut`,
and what is attached under that writer string is **the stream the caller gave**; the original implementation, after every write, did a full
`Flush()`, flushing the stream underneath along with it, with no relation to whether autoFlush was on or off. So a call that "gives a
`BufferedOutputStream` and then asks for a PrintStream that does not flush itself" does not get what it asked for:
every print goes through that buffer straight to the bottom, while Java leaves it sitting there.

Why the two sides differ: Java builds its `charOut` on **this** (`new OutputStreamWriter(this, charset)`),
and the bytes the text is encoded into go back to the stream underneath through `PrintStream.write(byte[], off, len)`, and `write(byte[])`
itself flushes according to autoFlush — so when Java writes text, "if autoFlush is on it flushes every time, and if it is off it never flushes".

The fix: `OutputStreamWriter::FlushBuffer()` (encode the characters already accepted into bytes and hand them to the stream underneath, without touching that stream)
moved from protected to public. `PrintStream` adds `HandOver()`: first `FlushBuffer()`, then **only when
mAutoFlush** `mOut->Flush()`. All four text-writing paths now go through it. The one in `Close()` is still a full
flush (before closing, everything has to be handed over). `System.out` and `System.err` are built with `autoFlush=true`
(`System.cpp`), and are not affected.

Comparison before the change (the same machine, the new case): `PrintStream.cpp` was swapped for the HEAD version and libcore rebuilt.
10 of the 26 lines of `WhenAStreamThatIsToldToFlushItselfDoes` were red — the lines with autoFlush off expected
"not a single byte reached the sink". Before the change the answers were things like `5`, `3`, `2,6,8` (every print went through).
After the change, 21/21.

**One existing assertion was changed (disclosed)**: the comment of `TextReachesTheStreamWithoutAnExplicitFlush` says in its own words
that this is "one place that differs from Java", and asserts that after `print("abc")` the sink already has 3 bytes —
that is exactly the shape of this defect. The case was renamed
`TextStaysInTheStreamItIsHandedToUntilThatOneIsFlushed` and asserts as Java does: after print the sink
is 0, and only after `Flush()` is it 3.

### 5.26 An array or a text that is not there, and a piece that is not inside it, are not rejected when writing (fixed, three places)

When Java's `PrintWriter` writes a character array, it first **asks that array itself for its length**
(`write(buf, 0, buf.length)`), so when the array is not there it throws `NullPointerException`;
when it writes a piece of text, the length is checked on the `String.getChars` side, and if it is not inside the text it throws
`StringIndexOutOfBoundsException` (the two-argument character-array version is `IndexOutOfBoundsException`).
Both are unchecked and pass all the way out of `PrintWriter` — what the caller gets is "rejected", not "written".

None of the three places in COMO asks: `Write(Array<Char>&, off, len)` and `Write(String, off, len)` hand the thing straight
to the writer underneath, and that writer takes `Substring(0,0)` for a text that is "not there", and for a piece of length 0
writes not a single character, and the answer is still NOERROR — the caller cannot tell that it wrote nothing.
(Earlier this path looked right, only because `StringBuffer::Append`, given a text that is not there, writes the
four characters `null`: `print(an object holding an empty text)` therefore used to hand over `null`. That was not this layer writing it right.
After the change, this line became a rejection.)
`Println(Array<Char>)` also threw away the answer of `Print`: when the array is not there, the separator at the end of the line is still written,
so a "line" is left half done.

The fix: ask before the two writes — if the array or the text is not there, answer `como::core::E_NULL_POINTER_EXCEPTION`;
if either `off` or `len` is negative, the start falls past the length, or the piece asked for is longer than what is left, answer
`como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION`; write not a single character, and do not record trouble
(what Java throws is unchecked, and `trouble` is not set). `Println(Array<Char>)` now hands the answer of `Print`
back — when rejected, it does not even write the separator.

Comparison before the change (the same machine, the new case): `PrintWriter.cpp` was swapped for the HEAD version and libcore rebuilt.
7 of the 14 lines of `WhatIsRefusedRatherThanWritten` were red (expected
`NullPointerException` / `IndexOutOfBoundsException`, before the change ec=NOERROR): writing a text that is not there,
writing a character array that is not there, `print` and `println` of a character array that is not there,
`write("abcdef", 1, 9)`, `write("abcdef", -1, 2)`, `write("abcdef", 3, 20)`. After the change, 19/19.


### 5.27 The date used to compute a daylight-saving transition carries the machine's own time zone (fixed)

Java's `SimpleTimeZone.getOffsets` first wants a date **with no time zone**
(`cal.newCalendarDate(TimeZone.NO_TIMEZONE)`, and `NO_TIMEZONE` is null), then fills in
"the moment + rawOffset" and asks it which year it is. `getTransition` counts which weekday on this date,
and finally `cal.getTime(cdate)` turns this date back into milliseconds — because the date has no time zone, the statement in `getTime`
`ms - zoneOffset` subtracts 0, and what comes back is exactly the UTC milliseconds of that instant.

COMO writes this sentence as `cal->GetCalendarDate(date + mRawOffset, cdate)`, and on `ICalendarSystem` there are
**both** `GetCalendarDate(Long, ICalendarDate*)` (fill into the given date) and
`GetCalendarDate(Long, AutoPtr<ICalendarDate>&&)` (hand over a new date). `cdate` is an `AutoPtr`,
and C++ picks the latter — so the date with no time zone that was just about to be used is thrown away, and what comes back is a new date in **the machine's default time zone**
(this machine, Asia/Shanghai, +8h). After that, every `GetTime` subtracts 28800000.

The symptom: for a zone with a daylight-saving rule, both transition moments are early by that machine's time-zone offset as a whole. The US rule
(`MAR,2,SUNDAY,2:00` / `NOV,1,SUNDAY,2:00`) should answer standard time at 2000-03-12 03:00Z
`-18000000`. COMO answered daylight time `-14400000`. At 2000-11-05 03:00Z it should answer daylight time. COMO answered standard time.
**On another machine, the size of the error follows that time zone — when the default time zone happens to be +00:00, this defect is completely hidden.**

The fix: hand `cdate.Get()` to that sentence, and it still takes "fill into the given date".

Comparison before the change (the same machine, the new case): 22 lines of `WhatAZoneSaysAboutItselfAndAboutMoments` were red —
six zones with rules × two transition moments × (`getOffset(long)` and `inDaylightTime`). After the change, 8/8.
All 12 mutation groups turned red (including the two groups "both boundaries changed together", see §6.12).
### 5.28 A window throws away the answer of the hand underneath it, and answers the wrong family when the two ends are written backwards (fixed)

Both places are in `libcore/src/como/util/ArrayList.cpp`. They were turned up by the 4860 lines, compared one by one, of the
`java.util.ArrayList` reference oracle of batch 33 (§6.14).

**(a) Three methods of `Sublist` throw away the answer of the hand underneath.** `GetIterator` writes
`GetListIterator(lit); it = std::move(lit); return NOERROR;` — when the one underneath rejects
(the most common case is "the table behind this window was changed behind its back"), the walk therefore answers
`E_CONCURRENT_MODIFICATION_EXCEPTION`, `lit` stays empty, and this sentence still answers
"done", handing back a walk that is not there. The case then asks it `HasNext` →
**the whole process segmentation-faults** (rc=139, no gtest summary line). It was located by a line-by-line
`fprintf(stderr, ...)` in the case. The last line before the crash was
`spec=col:1,2,3;mk:0,2;a:9 ask=vstr`. In the same file, `Sublist::Remove` and
`Sublist::RemoveRange` **were already written with `FAIL_RETURN`** (ArrayList.cpp:939,
:957). `Add` / `AddAll` / `GetIterator` did not follow — "its own people disagree" is
the fastest clue for finding this kind of hole. The fix: all three places `FAIL_RETURN`.

**(b) `subList(from, to)` answers IndexOutOfBoundsException when the start is later than the end.**
Java's `ArrayList.subListRangeCheck` is three sentences: the first two (`fromIndex < 0`,
`toIndex > size`) answer `IndexOutOfBoundsException`, and the third,
`fromIndex > toIndex`, answers **`IllegalArgumentException`** — `subList(0,-1)`
and `subList(3,2)` both fall on this branch. COMO's `SubListRangeCheck` folds the three sentences into
one `if`, and always answers `E_INDEX_OUT_OF_BOUNDS_EXCEPTION`. The fix: split into two sentences in order,
the order following Java (first ask whether either end sticks out, then ask whether the start is later than the end).

Comparison before the change (the same machine, the same new case): (a) is a process crash, with no summary line; (b) is
the line `mk:0,-1` expecting `!IllegalArgumentException` and getting
`!IndexOutOfBoundsException`. After the change, 34/34. All 12 mutation groups turned red (script
`/home/xilong/hd8t/tmp/mut33.py`), of which group 2 is exactly the one guarding (a);
`Add` / `AddAll` **have no check of their own** — after the window has itself checked the index and the modification,
the hand underneath almost never has a reason to reject, so they are only the closing of the same fault.
It is not claimed that they have a check.

**One existing assertion was changed (disclosed)**: `main.cpp`'s
`TestASubListIsAViewOfTheList` originally asserted that `SubList(3, 2, noView)` answers
`como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION` — that is exactly the shape of (b), and
what Java answers is `IllegalArgumentException`. It was changed to
`E_ILLEGAL_ARGUMENT_EXCEPTION`, and the case says why.

**Four more places of the same shape, not changed this round (filed, see §8.10)**:
`AbstractSequentialList::GetIterator` (AbstractSequentialList.cpp:129),
the two `GetListIterator` sentences of `Collections::Reverse` (Collections.cpp:62-63),
`Collections::UnmodifiableList::ListIterator` (Collections.cpp:709),
`HashSet::GetIterator` (HashSet.cpp:83).

### 5.29 When the one being put in is rejected, the batch still answers done, and a null key on an empty table (fixed)

Both places were turned up by the 5251 lines of the `java.util.TreeSet` reference oracle of batch 34 (§6.15).

**(a) `AbstractCollection::AddAll` throws away the answer of `Add`, and reads a Boolean nobody wrote.**
It used to be written as

        Boolean result;
        if (Add(e, &result), result) { ... }

The comma form keeps only the second effect of `Add`. `Add` saying "I will not take it" is treated as "taken, but nothing changed";
and when `Add` fails, nobody writes `result`. What is read is the value left by the previous turn (on the first turn
it is uninitialized). The visible consequence is on a window: Java's `AbstractCollection.addAll` also
walks `add()` one by one, so "addAll a 3 into `subSet(2,5)`" is
`IllegalArgumentException`; here it answers `false` and says nothing. The caller thinks 3 was
rejected, when in fact it was not even asked. The fix (`AbstractCollection.cpp`):

        Boolean result = false;
        FAIL_RETURN(Add(e, &result));

— whatever the one being put in says, the batch being put in says the same. Evidence:
the family of 24 lines `col:1,2,3,4,5;mk:ss:2,5`. Before the change, expected
`!IllegalArgumentException` / got `false`. After the change, all 5251 lines pass.

**(b) An empty table asked `ceiling(null)` answers NullPointerException.** The four
`TreeMap::Get*Entry` put `KeyThatCanBeCompared` **before** walking in, so even a table
that "has nothing in it" rejects first. Android's `TreeMap.getCeilingEntry` calls it only
**during the walk** that `compare()` happens — when the table is empty the loop does not take a single step,
`compare()` is never called, and the answer is "none". `Contains` in the same class does not accept
a null key, but that is a sentence Android writes plainly in `getEntry`,
`if (key == null) throw new NullPointerException()`, which has nothing to do with comparing, so on an empty table
`containsKey(null)` answers NPE on **both** sides (this line is therefore not in the difference). The fix: move
`KeyThatCanBeCompared` into the loop — what is rejected is the act of "comparing", not this question.
Evidence (measured on that Android copy of TreeMap): on an empty table, `ceilingKey(null)` /
`floorKey(null)` / `higherKey(null)` / `lowerKey(null)` and the four `*Entry` are all
`~`. After one element is put in, the same calls are all NPE. The stack is
`compare(TreeMap.java:1323)` ← `getCeilingEntry(TreeMap.java:400)`.

**8 existing assertions were changed (disclosed)**: `test/bug_hunting/nullprobe/main.cpp`'s
`TreeMapNullKey.LowerEntry` / `LowerKey` / `FloorEntry` / `FloorKey` /
`CeilingEntry` / `CeilingKey` / `HigherEntry` / `HigherKey`, eight cases, assert "an empty table asked
about a null key answers NPE", and the `ANavigableMap()` they use builds exactly an empty table — the comment
above those eight cases itself says "Each of these compares the key it was given against the keys
it holds", and an empty table compares not even once. The fix is not to change the expectation to "does not reject". It is to make them ask
a table **holding one element** (a new `ANavigableMapHoldingOne()`), so the assertion "a null key is
rejected" still holds, and it agrees with Android. After the change, 89/89.

All 12 mutation groups turned red (script `/home/xilong/hd8t/tmp/mut34.py`). There was no equivalent mutation.

### 5.32 The nine places in `AbstractMap` that "walk through" follow a table that hands nothing over (fixed, 2026-10-24)

The stub in §5.31 also showed the base class: `GetSize`, `ContainsKey`, of `AbstractMap`,
`ContainsValue`, `Get`, `Remove`, `PutAll`, `Clear`, `Equals`, `GetHashCode`, `ToString`,
and the `GetIterator` of the two views, ten places, all "take `entrySet()` and walk on". Handing back null dereferences
a null pointer — Java answers `NullPointerException` in the same situation. The places in this family where **the answer was thrown away**
were closed at the same time (the codes of `GetEntrySet`/`GetIterator` are now handed back).

The fix: two small helpers in the file

```cpp
static ECode EntrySetToWalk(IMap* m, AutoPtr<ISet>& entries)   // m is null → NPE; hands back null → NPE
static ECode IteratorToWalk(ISet* entries, AutoPtr<IIterator>& it)  // hands back null → NPE
```

Those ten places became `FAIL_RETURN(EntrySetToWalk(...))` / `FAIL_RETURN(IteratorToWalk(...))`,
and not one was left.

The check (`test/libcore/como/util/hashmap/main.cpp`, 1 more case, 62 → 63):
`WhatTheBaseClassDoesWithAMapThatHandsOverNothing` asks the same stub for `GetHashCode`, `ToString`,
`ContainsKey`, `ContainsValue`, `Get`, `Equals` (it walks through only when the two sides have the same number of pairs), `Clear`.
Before the change it was a **segmentation fault** (rc=139). After the change all eight places answer `E_NULL_POINTER_EXCEPTION`.
`PutAll` and "`Equals` with a different number of pairs" **still answer NOERROR**: the former walks the table it was given,
its `entrySet` (what was given is an empty table), and the latter returns once the number of pairs has been compared — these two were expectations
written wrong while writing the test. Recorded here so the next person does not repeat them.

2 mutation groups: change "hands back null" in `EntrySetToWalk` to answer NOERROR → **segmentation fault** (rc=-11, exactly the shape
before the change); change "hands back null" in `IteratorToWalk` to answer NOERROR → **green**. This place **has no case**:
to reach it one would have to write another `ISet` stub whose `entrySet()` hands over a table, but that table's `GetIterator` answers null.
It was not written this round. It is left as "guarding against it", and recorded here as it is.

### 5.33 The collection family was closed the same way as §5.32 (fixed, 2026-10-24)

The same family: `AbstractCollection` (nine walks: `Contains`, two `ToArray`, `Remove`,
`ContainsAll`, `AddAll`, `RemoveAll`, `RetainAll`, `Clear`), `AbstractSet`
(`GetHashCode`, two places in `RemoveAll`), `AbstractList` (`AddAll`). They take an iterator and walk on.
Handing back null dereferences a null pointer — Java answers `NullPointerException` in the same situation. The fix is the same as §5.32:
one file-local `IteratorToWalk(ICollection* c, AutoPtr<IIterator>& it)` per file (one copy in each file, anonymous namespace, so the names do not collide),
which takes that answer and checks for null.

The check (1 new case in `test/libcore/como/util/collections/main.cpp`): `SetWithoutAnIterator`
(`GetIterator` answers null, `GetSize` answers 1) is asked `Contains` (once with a value, once with `nullptr`), `ToArray`,
`Remove`, `Clear`, `ContainsAll`, `AddAll`, `RemoveAll`, `RetainAll`, `GetHashCode` —
before the change a **segmentation fault** (rc=139), after the change all nine places answer `E_NULL_POINTER_EXCEPTION`.
Both of 2 mutation groups are red (`/home/xilong/hd8t/tmp/mut75.py`): `AbstractCollection` and `AbstractSet`
each change "hands back null" to answer NOERROR, and both become a segmentation fault (rc=-11).

**`AbstractList::AddAll` has no case**: to reach it one needs a real `IList` derived from `AbstractList`
(`CArrayList` implements `IList` itself and does not pass through here). None was built this round. It was changed to the same shape, and recorded as it is.

**One more of the same family, also with no case**: `TreeMap::AddAllForTreeSet` (what `TreeSet::AddAll` takes when
"what was brought is also an `ISortedSet` with the same comparator") throws away the answers of both `GetSize` and `GetIterator`,
and if null is handed back it gives that to `BuildFromSorted` to walk. A null check was added in the same shape (answering `E_NULL_POINTER_EXCEPTION`).
**There is no case**: to reach it one would have to hand-write an `ISortedSet` stub (besides the diamond, its `Comparator` must equal the other side's,
`GetSize` must answer non-zero, and `GetIterator` must answer null). None was built this round.

**The other twenty or so places that "throw away the answer of `GetIterator`" all walk their own table** (`TreeMap`'s own EntrySet,
`Hashtable`'s own entries, `Locale`'s own `HashSet`, `AttributedString`'s own map).
Outside input cannot get in. They cannot be asked unless their own implementation breaks, and they were not changed along with these.

**The same round also fixed `Collections::UnmodifiableCollection::GetIterator`**: it wraps the iterator of a collection
**given by the caller** into its own `_Iterator`, and the branch that hands back null had no check —
after `CreateUnmodifiableSet(such a collection)`, asking for the iterator answered NOERROR before the change and wrapped `nullptr`
(using it crashes). After the change it answers `E_NULL_POINTER_EXCEPTION`. The assertion was added in the same case. One mutation group (changing the null check back to
NOERROR) turned red (`/home/xilong/hd8t/tmp/mut76.py`). `UnmodifiableSet`/`List`/`Map` all go through
this one method. One fix covers the family.

**Two pits that were stepped in**:
1. A stub derived from `AbstractSet` hits the **diamond**: `AbstractCollection` and `ISet` each carry one
   `ICollection`. `Contains` has a virtual slot on each side, and the compiler reports "`ISet::Contains` is still pure virtual".
   One explicit sentence in the stub, `ECode Contains(...) override { return AbstractCollection::Contains(...); }`,
   is enough (`GetSize`/`GetIterator` are written explicitly as well).
2. `walked->AddAll(walked, &changed)`, "handing an `AutoPtr<ISet>` to a parameter that wants `ICollection*`,"
   does not compile. It needs `(ICollection*)walked.Get()` — the user conversion of `AutoPtr` only goes as far as `ISet*`
   and no further.

### 5.46 `floorDiv` / `floorMod` write the product out as it is, and at the edge of the type that is signed overflow (fixed, 2026-10-28)

Java writes both of these questions like this (`Math.java`):

```java
long r = x / y;
if ((x ^ y) < 0 && (r * y != x)) r--;      // floorDiv
return x - floorDiv(x, y) * y;             // floorMod
```

This library copied it character by character. **The answer has always been right**, because signed overflow in C++ wraps as two's complement on this machine, and after the wrap
it is exactly Java's answer. The problem is that "wrapping" is **undefined behavior** in C++: the compiler is allowed to treat it as not having happened,
and is allowed to deduce a boundary that does not hold at all. Fuzz does not reach it, and assertions do not see it — it **shows up only when a sanitizer is run**:

```
libcore/inc/como/core/Math.h:754:31: runtime error: signed integer overflow: -2 * -1073741824 cannot be represented in type 'int'
libcore/inc/como/core/Math.h:754:33: runtime error: signed integer overflow: 2147483647 - -2147483648 cannot be represented in type 'int'
libcore/inc/como/core/Math.h:765:31: runtime error: signed integer overflow: -2 * -4611686018427387904 cannot be represented in type 'long long int'
libcore/inc/como/core/Math.h:765:33: runtime error: signed integer overflow: 9223372036854775807 - -9223372036854775808 cannot be represented in type 'long long int'
```

The four lines come from the same new case `TheWholeNumberDivisionsAtTheEdgesOfTheType` (`floorDiv`/`floorMod` on
`INT_MAX` and `LONG_MAX`, divisor `-2`; and the minimum integer divided by `-1`). Java fixes all of these answers
(`floorDiv(2147483647, -2) = -1073741824`, `floorMod(2147483647, -2) = -1`,
`floorDiv(Long.MAX_VALUE, -2) = -4611686018427387904`, and the two minimum integers divided by `-1` are themselves / 0),
so **the check is not "the answer changed". It is "the answer is unchanged, and the report is gone"**.

Two fixes, both replacing "the product" with a question that does not have to compute the product:

- `FloorDiv`: `r * y != x` became `x % y != 0` (under truncating division `x = r * y + rem`, the two ask the same thing,
  and the remainder is always inside the type);
- `FloorMod`: `x - FloorDiv(x, y) * y` became "take the remainder first, and if the remainder and the divisor have opposite signs, add one divisor"
  (the definition of `floorMod` itself, and it never goes out of range the whole way; the line "minimum integer divided by `-1`" still answers 0 on its own, because the
  `%` there is itself undefined).

After the change, the same case on the aubsan tree: **only the line `external/fdlibm/src/s_rint.c:60` remains** (third-party code,
`1 << 31`, pre-existing, not in this library). On the release tree `testMath` is **23/23** (21 → 22 → 23: this round added
two cases, one for `nextUp/nextDown/nextAfter(float, double)`, and this one).

**The lesson**: wherever a writing such as `r * y` or `x - q * y` was copied character by character from Java, ask "does this intermediate result fit?".
`r * y` is especially dangerous on `long` (it is about equal to `x`, and `x` is already at the edge of the type).

### 5.45 `ByteArrayOutputStream.toString(charset)` decoded UTF-8 once, then read it again by charset (fixed, 2026-10-27)

The end of §5.44 noted "those three lines of `BA106`, put back into the table, are still red, and the answer is empty". This batch followed that, and the root is on the byte-stream side:

```cpp
return StringUtils::ToString(String(mBuf, 0, mCount), charsetName, desc);
```

`String(mBuf, 0, mCount)` **has already decoded the bytes as UTF-8 into characters** — `e4 b8 ad` becomes one character, U+4E2D;
after it is handed to `StringUtils`, that side truncates the character back to a byte (`U+4E2D & 0xff = 0x2D`), and what is read is exactly
a `-`. **Two decodings, and the original bytes were dropped once in the middle.**

The fix: read by bytes at this layer, without passing through "become text first":

```cpp
Charset::ForNameUEE(charsetName, charset);
StringFactory::NewStringFromBytes(mBuf, 0, mCount, charset, &desc);
```

The check is the `BA106` table: the three lines were put back, and **after the change the 27 lines match one by one** (before the change those three lines answered `-` or answered empty).
The existing 24 lines are unaffected.

Both of 2 mutation groups turned red (`/home/xilong/tmp/mut_125.py`): ignore the charset you named (always read as ascii),
and do not hand the last byte being written out to the decoder.

**The lesson**: `String(Array<Byte>, off, len)` is **decoding**, not "stuffing bytes into characters". Wherever the original
bytes are needed, they have to be taken from the byte array itself. They cannot be taken again from a `String` that has already been decoded into text.

### 5.44 The charset line of `StringUtils::ToString` went from a stub to an implementation (2026-10-27)

`StringUtils::ToString(str, charsetName, decodedStr)` used to be only one sentence,
`return E_UNSUPPORTED_OPERATION_EXCEPTION;` — an **empty implementation**, not "not its turn yet". This batch made it
real: take the charset by name (`Charset::ForNameUEE`), turn "one character, one byte" in the argument back into a byte
array, and hand it to `StringFactory::NewStringFromBytes`.

The three rules follow Java. **The check was not deduced backward from the implementation.** It was moved from the Java reference values of the `BA106` batch:

| Input | By | Java answers | This library after the change |
|---|---|---|---|
| `e4 b8 ad` | `utf-8` | U+4E2D (one character) | the same |
| `e4 b8 ad` | `ascii` | three U+FFFD | the same |
| anything | a name that does not exist | `UnsupportedEncodingException` | `E_UNSUPPORTED_ENCODING_EXCEPTION` |

These three land in `testStringUtils` (15 → 16 cases, `ReadsBytesAsTextInANamedCharset`).

**One place was not carried through, recorded as it is**: `ByteArrayOutputStream::ToString(charset)` takes another path — it
hands its own buffer to this method. Putting the three "with a charset" lines of `BA106` back into the table is **still red**: the third column answers empty rather than
text, which says there is still one place on that chain that is not connected (most likely in
`ByteArrayOutputStream::ToString(const String&, String&)`, or on the
`String(mBuf, 0, mCount)` it constructs). This batch did not keep following it (that is the byte-stream side). `BA106` therefore stays
as it was, the three lines still outside the table, left for the next batch to follow from here.

**How this batch was done is worth keeping**: the thirty-odd batches this round were all "take the Java reference values first, then look at the implementation". This batch went the other way —
starting from a known empty implementation, **using Java reference values already checked elsewhere as the check** to check it. The check is still Java's.
Only the source is not a new probe.

### 5.43 After a StringReader is closed, three doors are still open (fixed, 2026-10-27)

Found while filling in the 23-segment run table for StringReader. After `close()`, Java's `StringReader`
**closes every door**: `read`, `ready`, `reset`, `mark`, and `skip` all pass `ensureOpen()` first, and answer
`IOException("Stream closed")`. This library only has `Read` and `Skip` passing `EnsureOpen()`:

```
c;rd      java !IOException     this library 0 (says it is not ready yet)
c;c;rs    java !IOException     this library - (reset still succeeds)
c;mk:1    java !IOException     this library - (the mark is still recorded)
```

**"Closed" is the same as not closed if even one place is missed**: the caller thinks it is asking a dead stream, and gets an answer.
This class of defect has already appeared once each in batches 66 and 67 (writing again after a BufferedInputStream is closed, and the exceptional values of FloatingDecimal).
Both were "some of its own people checked, and some did not".

One more along the way: `mark(-1)` is `IllegalArgumentException` in Java (first look at whether the reader is closed, then look at the sign of the
limit). This library used to accept it. Both places were filled in together: `IsReady`/`Reset`/`Mark` each add `FAIL_RETURN(EnsureOpen())`,
and `Mark` also adds the rejection of a negative limit.

The check is the 23-segment table added this batch: three segments were red before the change (`c;rd`, `c;c;rs`, `c;mk:1`), plus one line `mk:-1;r`.

### 5.42 `toString` of MathContext prints the rounding mode as a number (fixed, 2026-10-27)

Found while filling in the 28-line table for MathContext: every row that can be constructed differs in the third column (`toString`).

```
java   precision=9 roundingMode=HALF_UP
this library   precision=9 roundingMode=4
```

This is not a difference of the kind "both writings are right": Java's `MathContext(String)` **accepts only the form its own `toString`
prints** (`precision=N roundingMode=X`, and the mode must be a **name**), so after this library prints a number
it cannot be read back on the Java side — a round trip that ought to come back is broken, and the point of the text form of `MathContext`
is exactly this round trip.

The fix: `MathContext::ToString` uses the name of the enumeration (a new `NameOfTheRoundingMode` in the file,
eight names following Java's `RoundingMode`; a value it does not recognize falls back to the number, for defense).

**The existing case wrote the wrong behavior as the expectation**: `MathContextTest.ToString` originally asserted
things like `precision=7 roundingMode=6`, and was changed along with it to `precision=7 roundingMode=HALF_EVEN`.
This is the only place in this batch that touched an existing assertion.

**One note that does not go into the table**: `hashCode` did not enter the table. Java's `MathContext.hashCode()` is
`precision + roundingMode.hashCode() * 59`, and `hashCode()` of an enumeration constant is an **identity hash** —
two runs in a row on this machine happened to give the same value, but that depends on the identity of the object inside the JVM. Another machine or another start can change it,
and putting it in the table does not hold.

### 5.41 Byte's comparison also answers the difference (fixed, 2026-10-27)

When §5.40 changed Short, it noted "`Byte.compare` and `Character.compare` are the same shape, but they
each still have no table, so they are not changed yet". This batch gave Byte a table, and changed it along with the check.

The comparison before the change is the cleanest one of this batch: of 57 lines, only **column 4** (compare) of the 24-value segment differs —

```
Byte.compare((byte)2, (byte)0)     java answers 2   this library answers 1
Byte.compare((byte)-2, (byte)0)    java answers -2  this library answers -1
Byte.compare((byte)-128, (byte)0)  java answers -128 this library answers -1
```

The fix is the same as Short: `CByte::Compare` became `(Integer)value - (Integer)anotherValue`,
and the sentence "otherwise -1 or 1" in `core/ByteClass.cdl` became "answer the difference itself".
The existing `TestByteCompareAndHashCode` only asks pairs whose difference is ±1. It is green both before and after the change.

`Character.compare` is still waiting in §8, item 15, for its own table.

### 5.40 Short's comparison answers the sign. Java answers the difference (fixed, 2026-10-27)

Found while filling in the reference table for Short. `Short.compare` in Java is

```java
public static int compare(short x, short y) { return x - y; }   // the difference itself
```

`Byte.compare` and `Character.compare` are the same. Only `Integer.compare` and `Long.compare`
are `(x < y) ? -1 : ((x == y) ? 0 : 1)`. This library answered -1/0/1 for all four, so

```
Short.compare((short)2, (short)0)      java answers 2      this library answers 1
Short.compare((short)-32768, (short)0) java answers -32768 this library answers -1
```

A caller that uses the answer as a **distance** can see it (`if (compare(a,b) > 5)` and the like).

The fix: `CShort::Compare` became `(Integer)value - (Integer)anotherValue`;
the sentence "otherwise -1 or 1 to say which of them is the lesser" in `core/ShortClass.cdl` was changed along with it to
"answer the difference itself: this - anotherValue", and it says this is not the writing of Integer/Long.

**Why the existing case stayed green**: `TestShortCompareAndHashCode` only asked three pairs whose difference is ±1
((1,2), (2,1), (2,2)). The two writings give the same value on those three pairs. The check is the new 57-line reference table of this batch.

`Byte.compare` and `Character.compare` are the same shape. **This batch did not change them** (each still has no table,
and a change would have no check) — recorded in §8, item 15, to be changed when each one's own batch brings a table.

### 5.39 Read-only list: asking for a window that does not exist answers "done", and asking for its iterator is always rejected (fixed, 2026-10-26)

The list handed over by `Collections.unmodifiableList(...)` has two places, both in the same family as "throwing away the answer of the one underneath":

1. **Asking for a window that does not exist** (`subList(2,1)`, `subList(-1,2)`, `subList(0,9)`):
   both `UnmodifiableList::SubList` and `UnmodifiableRandomAccessList::SubList` are
   `mList->SubList(...); subList = new Unmodifiable...List(sub); return NOERROR;` — when the one underneath rejects,
   `sub` stays empty, so it **answers NOERROR and wraps "null" into a read-only window and hands it out**. Measured before the change: `subList(2,1)`
   answers NOERROR, and then asking the size of this window is a **segmentation fault** (`mList` is a null pointer). Java answers IllegalArgumentException /
   IndexOutOfBoundsException, and there is no window. The fix: `FAIL_RETURN(mList->SubList(...))`.

2. **Asking for its listIterator is always rejected**: `UnmodifiableList::GetListIterator(index, it)` starts with
   `VALIDATE_NOT_NULL(it)`, and `it` is `AutoPtr<IListIterator>&` (an out-parameter reference, and what is inside is empty when it comes in) —
   that sentence asks "is there a pointer inside this AutoPtr", so **every call answers E_POINTER_NULL_EXCEPTION**,
   and a listIterator of a read-only list has never been able to be constructed. That sentence does not apply to an out-parameter reference. Deleting it is enough.

These two places came out of the same reference-table run: the first version of the table had 20 lines. The `sub:2,1` lines, and the question after being wrapped into an empty window,
took the process away directly (rc=139; the last line before the crash was `STEP lin` / `STEP ssz`). After changing it to "if the window cannot be built, hand the rejection out",
the assertions got their turn to speak.

All 9 mutation groups are non-green (`/home/xilong/hd8t/tmp/mut_uc.py`, eight groups turned red, one a segmentation fault): each of the two SubList places changed back to
"throw the answer away", `VALIDATE_NOT_NULL(it)` put back, Remove / Set / Add of the walk each let through, `Set` / `Get` going straight through
to the list underneath, `Clear` going straight through. **"UnmodifiableList::SubList throws the answer away" was green the first time** — the table only uses
`ArrayList` to build the list. It carries IRandomAccess, so what is wrapped is `UnmodifiableRandomAccessList`, and that overload
was never reached. After seven lines were added that build the list with `LinkedList` (no random access), it turned red. **When a mutation does not turn red, first ask "did this place get reached".
It is the same shape as batches 59, 60, 61, and 67. This is the fifth time.**

### 5.38 The list of `Arrays.asList`: something that cannot be removed is said to have been removed, and clear answers "done" (fixed, 2026-10-26)

What `Arrays::AsList` hands over is a fixed-length list (Java's `Arrays$ArrayList`): `set` writes through onto the array,
and `add`/`remove`/`clear` are all UnsupportedOperationException. Four places on this side answered wrong:

| What was asked | Java | This side before the change |
|---|---|---|
| `remove(2)` | UOE | **answers true**, and removed none (the array is still 1.2.3) |
| `clear()` | UOE | **answers NOERROR**, and removed nothing |
| `iterator().remove()` (after a next) | UOE | **answers ConcurrentModificationException** |
| `iterator().remove()` (before any next) | UOE | answers IllegalStateException |
| `subList(2, 1)` | IllegalArgumentException | answers IndexOutOfBoundsException |

The root of all four is "throwing away the answer of the one underneath":

1. Both loops in `AbstractCollection::Remove` are `it->Remove(); *changed = true; return NOERROR;` —
   when the walk rejects, it still answers "removed". Changed to `FAIL_RETURN(it->Remove())`. It answers changed only when something was really removed;
2. `AbstractList::Clear` is `RemoveRange(0, size); return NOERROR;` — changed to hand back the answer of RemoveRange
   (`AbstractList::RemoveRange` itself was also throwing away the answer of `it->Remove()`, and was changed to FAIL_RETURN as well);
3. `AbstractList::Itr::Remove` turns **any** failure of `mOwner->Remove(mLastRet)` into CME. Java turns only one kind:
   `IndexOutOfBoundsException` (that is the mark of "the list was changed behind the walk's back"). The others are handed out as they are — the
   UOE given by a fixed-length list was therefore swallowed into CME. Changed so that only E_INDEX_OUT_OF_BOUNDS / E_ARRAY_INDEX_OUT_OF_BOUNDS are turned;
4. `AbstractList::Sublist` also answers "the start is after the end" as IndexOutOfBoundsException. Java is IAE
   (the same shape as the ArrayList place in batch 33. That side was changed. This place did not follow).

One more that is not "throwing an answer away" was filled in: the walk of a fixed-length list in Java is a class **of its own** (`Arrays$ArrayItr`).
`remove()` answers UOE whether or not it has walked. This side used `AbstractList::Itr` (which answers ISE first). So `ArraysArrayList`
also gives a walk of its own (`ArraysArrayIterator`: hand over elements, and `Remove` is always UOE).

Comparison before the change: 5 of the 20 newly added specification lines were red (exactly the five places in the table above). After the change, 20/20.

**A pit that will be stepped in again (this time it was almost taken for fixed)**: the macro inside `FAIL_RETURN(ec)` is
`do { ECode ec = expr; if (FAILED(ec)) return ec; } while (0)` — **it declares a variable named `ec` itself**.
When the variable already in hand is handed to it as it is (`FAIL_RETURN(ec)`), that initializer refers to **this newly declared `ec`, which has not been assigned yet**,
so it reads a meaningless value and returns nothing, and the function walks the success path to the end. The appearance is "after the change it still answers NOERROR",
while the source looks completely correct. `if (FAILED(ec)) { return ec; }` is what is right.

9 mutation groups, eight turned red (`/home/xilong/hd8t/tmp/mut_asl.py`): each of the four "throw the answer away" places changed back, Itr::Remove turning everything into
CME again, that `FAIL_RETURN(ec)` sentence removed, the two ends of the window written backwards answering IOOBE again, `ArraysArrayList` using the walk of `AbstractList` again,
and remove of the new walk answering success. **The green group is `AbstractCollection::Clear`** — a list's `Clear` takes
`AbstractList::Clear`, so this place cannot be asked in this round's table. It was changed to Java's contract (a collection's clear is, one by one,
`it.remove()`, and a rejection is handed out), but there is no check. Recorded here as it is.

### 5.37 A length that is not positive was accepted by `checkFromIndexSize` (fixed, 2026-10-26)

`Objects::CheckFromIndexSize(fromIndex, size, length)` used to reject by a formula like this:

```
(fromIndex < 0) || (size < 0) ||
    (((length - size) < fromIndex) && ((length - fromIndex) < size))
```

Java's formula is `(length | fromIndex | size) < 0 || size > length - fromIndex`. The two differ only when the two subtractions
wrap: with `length = Integer.MIN_VALUE`, `fromIndex = 1`, `size = 0`, `length - fromIndex`
wraps to `Integer.MAX_VALUE`, so the second conjunct answers false, and the whole formula answers false — **a length that does not exist at all was accepted**,
and it also answered `fromIndex`. Measured, Java and this side (before the change):

```
Objects.checkFromIndexSize(1, 0, Integer.MIN_VALUE)   java: IndexOutOfBoundsException
                                                      this side before the change: answers NOERROR, and the result is 1
```

The fix is written as Java's formula: first look at whether each of the three is negative (`length` is looked at on its own too), then ask `size > length - fromIndex`;
when neither is negative, that subtraction no longer wraps.

**Two things along the way, both found only in this batch**: **`Objects.cpp` was never compiled into libcore** (it is not in the source list of `como_util`,
so `libcore.so` does not have this class either), and **it has no `COM_PUBLIC`** (even if compiled in, the release tree cannot export it).
Both were filled in, and `Objects.h` was added to the table of deployed headers. Comparison before the change: both new cases of `testObjects` were red.
What was red in the reference table is exactly the line `cfs:1,0,-2147483648`.

14 mutation groups, all turned red (`/home/xilong/hd8t/tmp/mut_obj.py`): swap the formula back to the old one, stop looking at `length` on its own,
change the boundary of `checkIndex` from `>=` to `>`, `checkFromToIndex` no longer looks at `toIndex > length`, `from > to` becomes
`from >= to`, `equals` degenerates to "the same pointer", deep equality compares only the length and not the elements, stop looking at whether the two arrays are the same length,
the second number does not take part when hashing two numbers, the hash of "none" answers 1, `toString` answers an empty string for "none", `toString(o, d)` ignores d,
a null comparator is still called (segmentation fault), `requireNonNull(o, message)` does not reject.

### 5.39 A BitSet constructed with no arguments has room for not a single word (fixed, 2026-10-27)

Found while filling in the 34-segment run reference table for BitSet. Java's no-argument construction is

```java
public BitSet() {
    initWords(BITS_PER_WORD);   // first give room for one word
    sizeIsSticky = false;      // but it can grow at any time
}
```

So `new BitSet().size()` answers **64**, and `new BitSet().set(0, size())` sets all of 0..63.
This library's `BitSet::Constructor()` wrote only two sentences:

```c
mWordsInUse = 0;
mSizeIsSticky = false;
```

`mWords` keeps not a single word, and `Size()` is `mWords.GetLength() * 64` — so it answers 0.
"Set all" sets none. What is red in the reference table is exactly those two segments (`n;size;…` and `n;s;…`).

The fix: add one sentence following Java, `InitWords(BITS_PER_WORD)` (`mSizeIsSticky` is still false).
Note that `new BitSet(0)` is not the same as no arguments: the former is "room for zero words", and `size()` answering 0 is right.
This library's `Constructor(nbits)` was already right.

All 9 mutation groups turned red (`/home/xilong/tmp/mut_95.py`), and one of them is putting this fix back.
**One group was written wrong in the first version**: stuffing `result = true;` in front of `return NOERROR;` of `Intersects` is green
— that `return` comes right after `result = true;`, so it is the same as changing nothing. Changing it to "answer true as soon as it enters"
turns red at once. **When a mutation anchor lands on a place that "was already written this way", not turning red is natural.**

### 5.38 Narrowing of a boxed value used a C++ cast (fixed, 2026-10-27)

Found while filling in the reference tables for `CDouble` / `CFloat`. All four narrowing methods are a direct cast:

```c
// libcore/src/como/core/CDouble.cpp
ECode CDouble::IntegerValue(Integer& value)
{
    value = static_cast<Integer>(mValue);   // when it does not fit, C++ guarantees no result
}
ECode CDouble::ShortValue(Short& value)
{
    value = mValue;                         // even the static_cast is omitted
}
```

Measured (x86): `intValue` of `1.797e308` and of `Infinity` answers `-2147483648`, `longValue` answers
`-9223372036854775808`, and `byteValue`/`shortValue` answer 0. `NaN` is the same. Java's rule is in
JLS 5.1.3: **what is not a number answers 0, what does not fit answers MAX / MIN of that kind of number**, and the rest is truncated toward zero; and
`byte` / `short` are **converted as int first and then truncated**, so `(byte)1.797e308` is `-1` (`int` saturates to
`0x7fffffff` and then truncates to a `0xff`), not 0. What is red in the reference table is exactly 7 lines: `1.797e308`,
`Infinity`, `-Infinity`, three kinds of `NaN`, `2^53`, `2^53+2`.

The fix: each of the two files adds a pair of file-local helpers `NarrowToInteger94` / `NarrowToLong94` (NaN → 0,
saturate at both ends, otherwise cast). `ByteValue`/`ShortValue` take the integer one and then truncate. The float copy is the same
(float is promoted to double before the judgment, and the value is not lost).

All 10 mutation groups turned red (`/home/xilong/tmp/mut_94.py`). **One group is an equivalent mutation**: removing the
**lower-bound** sentence of int shows no difference on this machine — x86's `cvttsd2si` already gives `MIN` for a negative that is out of range,
the same value as Java's saturation. This sentence is kept because other machines do not guarantee it (the same reason as the group
"unsigned addition changed to signed" in batches 63 and 64).

### 5.37 The two questions about an exceptional value answered "done" and wrote not a single character (fixed, 2026-10-27)

Found while filling in the reference table of "the digit face written out" for `FloatingDecimal`. For positive and negative infinity and `NaN`
(this class is called exceptional, and there are no digits to speak of):

```c
// libcore/src/como/misc/FloatingDecimal.cpp, ExceptionalBinaryToASCIIBuffer
ECode ...::DigitsRoundedUp(Boolean& roundedUp)
{
    Logger::E("FloatingDecimal", "Exceptional value is not rounded");
    return NOERROR;          // not a single character was written into roundedUp
}
```

`DecimalDigitsExact` is exactly the same. The caller gets **the leftover value of its own variable**, and the answer is "done".
All four questions in Java throw `IllegalArgumentException` here (the original words of the `getDigits` sentence are
`Exceptional value does not have digits`), while in the same class, reading the same batch of digits,
`GetDecimalExponent` and `GetDigits` were already rejecting — **its own people disagree** is again the fastest clue.

The fix: both places answer `E_ILLEGAL_ARGUMENT_EXCEPTION` (the log stays, the same shape as the other two questions).

The contract text of these four questions in `IFloatingDecimal.cdl` all used to say "Always answers NOERROR",
which matches neither the implementation (the first two questions reject) nor Java (all four reject). They were changed together to

```
 * Returns E_ILLEGAL_ARGUMENT_EXCEPTION when this number is one of the
 * exceptional ones, which have no figures to ask about.
```

Only the comment was touched. The metadata is unchanged byte for byte (the generated product does not need to be compared).

Comparison before the change: what is red in the reference table is exactly three lines — `Infinity`, `-Infinity`, `NaN`, and only the last two columns differ
(`…|1|0|0|1|1|**1**|**1**` against Java's `…|1|0|0|1|1|**!IllegalArgumentException**|**!IllegalArgumentException**`).
After the change the 483 lines match one by one.

All 9 mutation groups turned red (`/home/xilong/hd8t/tmp/mut_fd93.py`). There is no equivalent mutation. Two of the groups are
putting this fix back. **One mutation was written wrong in the first version**: changing `IsExceptional` to
`(mNDigits == 0)` is green — `mNDigits` of a non-exceptional value is never less than 1, so that formula is always false on them,
the same as the `false` that was replaced. Changing it to `true` turns red at once. **When a mutation does not turn red, first look at "whether what was changed
can actually take that value on this family of inputs".**

### 5.36 An empty deque that adds itself in was rejected (fixed, 2026-10-26)

`ArrayDeque::AddAll(c)` takes another branch for "the container is itself": first copy what it holds, then put them on the tail one by one, and finally answer
`E_CONCURRENT_MODIFICATION_EXCEPTION` — Java 17 does answer this way. The copy is invalidated by its own
modifications while being put in, `next()` throws `ConcurrentModificationException`, and what was put in **stays inside** ([1,2,3] becomes
[1,2,3,1,2,3]).

What is wrong is **the empty branch**: an empty copy never takes a step, so it never sees that modification. Measured on Java:

```
new ArrayDeque<>().addAll(self)               -> false, size 0, does not throw
new ArrayDeque<>(List.of(1)).addAll(self)     -> CME,  size 2, [1, 1]
```

The fix: when adding itself, first look at `0 == mSize`. If so, answer `NOERROR` and `changed` is false, and put nothing in. The rest stays as it was.
Comparison before the change: this place was swapped back to HEAD and libcore rebuilt. Both new cases (`AnEmptyDequeThatTakesItselfInIsToldNothingChanged`
and the reference table) were red. What is red in the reference table is exactly those two lines (`n;aas;…` and `n;al:1;cl;aas;…`).

All 12 mutation groups turned red (`/home/xilong/hd8t/tmp/mut_adq.py`): remove the empty check of this place, the mask of SlotOf short by one bit,
TakeOutLast reads `mSize` instead of `mSize - 1`, the head of AddFirst walks backwards, the short-distance move of RemoveAt moves one slot less,
WhereIs no longer splits by direction, contains(null) answers true, Clear does not record the modification, the position recorded by the descending walk is computed wrong, after growing the head is not returned to zero,
it still takes when empty, and deleting by value deletes nothing. **There is no equivalent mutation.**

### 5.35 `Class::GetCanonicalName` still hands over the short name (fixed, 2026-10-25)

Found while filling in the cases for `CClass`: the empty class object built by `new CClass()` uses `ForName(canonicalName)` to look up
the coclass it describes in the metadata, and the result is

```
GetName(CString coclass)        = "CString"
GetCanonicalName(...)           = "CString"      ← not one character different from GetName
ForName("CString")              = E_ILLEGAL_ARGUMENT_EXCEPTION (0x8000000b)
ForName("como::core::CString")  = success
```

The implementation of `GetCanonicalName` is `name = mName;` — the same sentence as `GetName`, **without the namespace**.
Java's `getCanonicalName()` is a **fully qualified** name (`java.lang.Integer`), and what this library's `ForName` accepts
is exactly a fully qualified name, so "the name the class answers cannot look this class back up".

The fix: when `mNamespace` is non-empty, answer `mNamespace + "::" + mName`, otherwise answer `mName` (built-in types and array types
have no namespace, and the name is unchanged). Nothing else in the whole tree calls `GetCanonicalName` (`grep` was run). The change is only this one place.

The check: `TestANameIsWhatAnswersAndWhatIsLookedUp` in `testClass` (`GetCanonicalName` must equal
`como::core::CString`, `ForName(it)` looks the same class back up, and a name it does not know is rejected). A mutation that changes the implementation back to
`name = mName;` turns red at once (`/home/xilong/hd8t/tmp/mut80.py`).

**Changing `GetName` or changing `GetCanonicalName`**: `GetName` answering the short name is **an established convention of this library** (the metadata
`IMetaCoclass::GetName` also answers "CClass", and the existing 7 cases and the metadata cases all assert it that way), so it is kept;
what is wrong is that `GetCanonicalName` copied that sentence of `GetName`. The comment of `GetName` in `IClass.cdl` says
"the full CDL name of a coclass" — **that sentence does not match the implementation**. It is a pure comment error, left for the next time the cdl is touched,
to be changed in passing (changing it would regenerate the metadata of the whole libcore, and this round did not pay that price for one comment).

### 5.34 `IOs::Readlink` takes the process away when it receives a path of "no text" (fixed, 2026-10-25)

`testBugHuntLibcoreArgs` (asks every libcore method with "something the caller cannot be stopped from not giving",
and each call runs in a child process) reports 4 places that do not answer on the aubsan tree. One of them is

```
FAULT COs IOs::Readlink argument 0 (String) given no text at all: left the process
```

The stack (ASan): `Linux::Readlink` → `__interceptor_readlink` → `strlen` on the path inside libc reads 0.
`Linux::Readlink` hands `path.string()` straight to `readlink(2)`, **with no null check**. It cannot be seen on the release tree
(glibc answers `EFAULT` for an empty path, which only counts as "answered"). ASan's interceptor does `strlen` itself first and crashes.

The fix: check `path.IsNull()` on entry, and answer `E_POINTER_NULL_EXCEPTION` (the same writing as the `getpwnam` line in the same file).
After the change, `LIBCOREARGS_ONLY=COs` is 1176 calls and 0 places that do not answer on **both trees**. Before the change, aubsan was 1 place.

**The same family was closed together (the evening of 2026-10-25)**: the other 20 functions in `Linux.cpp` that "read a name themselves" also
got a null check — `Access`, `Chmod`, `Chown`, `Lchown`, `Link`, `Rename`, `Symlink` (both names are checked),
`Lstat`, `Stat`, `StatVfs`, `Mkdir`, `Mkfifo`, `Remove`, `Open`, `Realpath`, `Unlink`,
`Listxattr`, `Getxattr`, `Setxattr`, `Removexattr` (for the last three, both `path` and `name` are checked),
all answering `E_POINTER_NULL_EXCEPTION`. They would not have crashed (glibc answers `EFAULT`). What was changed is the difference between "answered but did not
reject" and Java's `NullPointerException`.

**Deliberately not checked (these parameters can be "none" in Java to begin with)**: of `Pisces_Getaddrinfo`,
`node`/`service` (null is loopback), `interfaceName` of `IoctlInetAddress`/`IoctlMTU` (null is any
interface), `address` of `Inet_pton`, `value` of `SetsockoptIfreq`, and the ones that already have their own handling,
`Getenv`/`Setenv`/`Unsetenv`/`Getpwnam`/`If_nametoindex`. **This tier cannot be cut with one stroke**: rejecting
null of `getaddrinfo` as well would change the meaning of "any address".

**The other 3 of those 4 places on the ASan tree are not defects. They are the time budget of the measuring tool**: when `IReporter::AddText` receives
a text of 720,000 characters, the child process's budget is **2 seconds** (`kTimeoutSec`), while printing with ASan takes more than ten seconds
(measured: with the budget raised to 120 seconds, the same group of 18 calls finishes in 19 seconds, 0 places that do not answer; the release tree is 1.06 seconds).
The fix: the budget is chosen by the build (30 seconds under `__SANITIZE_ADDRESS__`, otherwise 2 seconds), and
`LIBCOREARGS_TIMEOUT_SEC` was added as an environment variable to override it. **The budget judges "did it answer", not "was it fast"**.
Widening it does not hide a real hang (a real hang never answers).

### 5.31 A table that can say how many pairs it has, but cannot hand the pairs over, was treated as "nothing that can be copied" (fixed, 2026-10-24)

`HashMap::PutMapEntries` is `void`. The answers of `m->GetEntrySet(entries)` and
`entries->GetIterator(it)` are both thrown away, and it returns silently only when "null is handed back". So
`new HashMap(oddMap)` and `putAll(oddMap)` (`oddMap` says it has 2 pairs, but `entrySet()`
hands back null) answer **NOERROR and copy none**, and can even construct an empty table. Java's `putMapEntries`
is `m.size()` and then directly `for (Map.Entry e : m.entrySet())`. The same table answers
`NullPointerException` — "done" and "nothing to hand over" should not be the same answer.

The fix: `PutMapEntries` was changed to answer `ECode`. All three answers of `GetSize`/`GetEntrySet`/`GetIterator`
are `FAIL_RETURN`. The two places that "hand back null" answer `como::core::E_NULL_POINTER_EXCEPTION`;
the four call sites (`HashMap::Constructor(IMap*)`, `PutAll`, `CloneImpl`,
`LinkedHashMap::Constructor(IMap*)`) were changed to hand that code back.

The check (1 new case in `test/libcore/como/util/hashmap/main.cpp`, 61 → 62):
- `MapWithoutAnEntrySet` (derived from `AbstractMap`, `GetSize` answers 2, `GetEntrySet` answers null):
  before the change both `PutAll` and `New` answer NOERROR, and `New` hands back an empty table; after the change both answer
  `E_NULL_POINTER_EXCEPTION`, and `New` hands nothing over;
- `MapThatCannotHandOverItsPairs` (`GetEntrySet` answers `E_UNSUPPORTED_OPERATION_EXCEPTION`):
  before the change that code was swallowed. After the change it is handed back as it is (this line guards `FAIL_RETURN` itself).

Both of 2 mutation groups are red (`/home/xilong/hd8t/tmp/mut73.py`): change "hands back null" to answer NOERROR,
and change `FAIL_RETURN(m->GetEntrySet(entries))` back to throwing it away. `testLinkedHashMap` 23/23.

**Two pits that were stepped in (each wastes a round)**:
1. **`AbstractMap.h` was not deployed to `bin/target/<configuration>/inc/como/util/`** — in the test,
   `#include <como/util/AbstractMap.h>` does not compile at all. A line was added in
   `libcore/inc/como/util/CMakeLists.txt`: `COPY(deploy_libcore_util_headers ...)`
   (of 18 headers, only 13 used to be deployed). Also, a derived class, besides `COMO_INTERFACE_IMPL_1(...)`,
   also has to write `COMO_INTERFACE_DECL()`, and `IID_IMap` in the macro expansion has to be visible at **file scope**
   (`using como::util::IID_IMap;`), or what is reported is, inside `comodef.h:225`,
   `'IID_IMap' was not declared`.
2. **`AutoPtr<IMap> p; CHashMap::New(IID_IHashMap, (IInterface**)&p);` is wrong**:
   what is handed back is the **IHashMap face**, stored as an `IMap*`. After that every virtual call lands in the wrong place
   (the first version was written exactly this way. The symptom is `PutAll` landing on `AbstractMap::PutAll`, and `GetIterator`
   dereferencing an empty table and segmentation-faulting, which looks like the implementation crashed). The right writing is
   `AutoPtr<IHashMap> hash; New(...); AutoPtr<IMap> p = IMap::Probe(hash);` —
   **to change the face, ask `Probe`. Do not force it in through `(IInterface**)`.**

### 5.30 Twelve classes do not reject, or answer the wrong code, when comparing with "none" (fixed, 2026-10-24)

`CompareTo` of `CInteger`, `CLong`, `CByte`, `CShort`, `CFloat`, `CDouble`, `CBoolean`, `CChar`, and
`CString`. `CompareTo` of each starts with "if `Probe(other)` cannot get it, `result = -1; return NOERROR;`,"
so `Integer(3)->CompareTo(nullptr, r)` answers NOERROR and `r = -1`. Every `compareTo` in Java
throws `NullPointerException` for null, while this library's own `BigInteger::CompareTo`,
`File::CompareTo` (`File.cpp:1033`, and the comment there already writes this), and `URI::CompareTo` have long answered
`E_NULL_POINTER_EXCEPTION`.

The fix: each of the nine `CompareTo`s adds one sentence before `Probe`

```cpp
if (nullptr == other) {
    return E_NULL_POINTER_EXCEPTION;
}
```

**Only the null line was added**: comparing with "another kind of thing" still answers a comparison result (`Integer` against `Byte`,
`String` against any `ICharSequence`). That is the **contract difference** recorded in §8.1 of the jsr166 document,
kept by a project-level decision, and not changed in passing.

**Existing assertions were changed (disclosed)**: each of the nine tests originally had a pair
`EXPECT_EQ(NOERROR, x->CompareTo(nullptr, result)); EXPECT_EQ(-1, result);` —
what they locked was exactly the behavior that was changed. They were changed to assert `E_NULL_POINTER_EXCEPTION`
(`test/libcore/como/core/{boolean,byte,char,double,float,integer,long,short,string}/main.cpp`).

**The same round followed this clue and found three more (`Date`, `Calendar`, `UUID`)**: their `CompareTo`
answers `E_ILLEGAL_ARGUMENT_EXCEPTION` for null (`UUID` also writes an ERROR log in passing).
Java is `NullPointerException` in every case. The fix is the same as above (null first answers
`E_NULL_POINTER_EXCEPTION`, "another kind of thing" still answers IAE by the old rule, and the log is written only in that case),
and the assertions were added in the three existing CompareTo cases (`testDate` 16/16, `testCalendar` 37/37,
`testUUID` 19/19). Together with the original nine, that is **12 classes**.

All 6 mutation groups are red (`/home/xilong/hd8t/tmp/mut71.py`, three groups, + `mut72.py`, three groups): remove
the null check of `CInteger` (back to NOERROR), also change "another kind of thing" to reject (the family of `Integer` against `Byte`
turns red at once), remove the null check of `CString`, and separately remove those of `Date`/`Calendar`/`UUID`
null checks.

**This round stepped in a pit of "running the wrong binary" (worth remembering)**: the `CString` and `CChar` test targets of libcore
are named **`testCString` / `testCChar`**, while `testString` / `testChar` are
other binaries such as `test/runtime/comostring` — I ran `testString` by the directory name, and that group of mutations
stayed green, until the full-suite regression reported `libcore/como/core/char/testCChar (3 passed / 2 failed)`
and it showed (the source was changed, what was built was another target, and what was run was still the previous binary).
**The check: `grep -oE "add_executable\(test[A-Za-z0-9]+" that-directory/CMakeLists.txt` once, to confirm the target name.
Do not guess from the directory name.**

## 6. Checked this round, and there is no defect

**The implementations of these two batches are both right. Recorded as they are, and not skipped because there is no red:**

- **`CRandom` (13 cases this round, 7 → 13, green both before and after the change)**: the whole chain from a seed to a number matches the JDK's
  `java.util.Random` value by value — the integer that takes 31 bits out, `NextBoolean` (takes one bit),
  `NextDouble` (26 bits and 27 bits, twice), `NextFloat` (24 bits), `NextLong` (32 bits, twice),
  `NextGaussian` (a pair over two turns; the second turn uses what the first turn left), `NextBytes` (one integer split into four
  bytes), `NextInteger(bound)` (a power of 2 takes the shift; the rest take the remainder and judge once more, the same writing as the JDK),
  and after `SetSeed` it starts over. Every byte in the array, and more than ten digits after the decimal point of the gaussian, were compared against the original values
  printed by the JDK, not "it looks like it". The evaluation order of the two halves of `NextDouble` is the only latent problem. See §5.14.
- **`CStringTokenizer` (12 cases this round, 7 → 12)**: skip delimiters, walk a piece, hand the delimiter back with it, and at the end answer
  `NoSuchElementException` without moving the caller's out-parameter, `CountTokens` asks without walking the string, and the delimiter set is changed in the middle of a walk
  (after the change it walks by the new one). Character by character the same as the JDK. Only the place where `NextToken` receives a null delimiter set was red. See §5.15.
- **The 8 cases of `CTreeMap` this round (34 → 42, green both before and after the change)**: a naturally ordered `Comparator` hands back null,
  `ContainsValue` (including asking "none", which answers false and does not reject), four combinations of "included / not included" at the two ends of a range,
  **the range of a descending window is computed from the descending end** (in descending order `subMap(C, false, E, false)` is backwards, and is rejected as
  `IllegalArgumentException`), `Equals` looks only at what was put in (it is also equal to a `HashMap` holding the same things),
  the two ends of an empty window answer `NoSuchElementException`, `Contains` of `EntrySet` recognizes a key-value pair,
  and an iterator that walks past the end answers `NoSuchElementException`.
  **Two expectations were written wrong in the first version**: for `subMap(B,false,D,false)` I wrote `BC` (the JDK is `{C}` — neither end is included,
  and only the middle one is left), and for descending `subMap(E,false,C,false)` I wrote `ED` (the JDK is `{D}`). The expectation was wrong, not the
  implementation. Both times it was changed back to the original value printed by the JDK.

- **`CBufferedReader` (8 cases this round, 0 → 8, green both before and after the change)**: `ReadLine` recognizes `\n`,
  `\r\n`, and a bare `\r`, three line endings, and does not hand the line ending back. An empty line is a line. A line at the end of the text with no line ending is also a line.
  **A line ending that straddles the edge of the buffer** (the buffer is 4 characters, `\r` falls at the end of this mouthful, and `\n` falls at the start of the next
  mouthful) is also joined — Java remembers this with `skipLF`, and COMO remembers it. `Mark`/`Reset` (even
  "invalidate the mark once readAheadLimit is passed" inside `fill()` was copied), `Skip` (if what is to be skipped is more than what there is,
  skip what is left), `Ready`, reading one character at a time, and reading into an array.
  **An expectation was written wrong in the first version**: buffer 4, and after the mark, at position 2, another 3 characters were read. I asserted that reset could still come
  back, while `delta(2) >= readAheadLimit(2)` — Java invalidates the mark at this same step (the JDK's
  `fill()` says it in black and white). The expectation was wrong, not the implementation.
- **`CBitSet` (10 cases this round, green both before and after the change)**: `ToString` (`{0, 1, 2, 3, 4}`,
  and ones that cross words such as `{0, 64, 128}`), `GetHashCode` (starting from 1234, each word multiplied by its position and then xor-ed —
  so `{64}` is 1232, and `{0, 64, 128}` comes back to 1234), `Get(from,to)` (the copy handed back
  is counted again from 0), `Flip(from,to)`, `And`/`Or`/`Xor`/`AndNot`, `Intersects`,
  `Length`/`Size` (after the highest bit is cleared the length returns to 0, and **the room that was given out is not given back**), `ToByteArray`/
  `ToLongArray`, `Set(index,value)` and `Set(from,to,value)` (clearing a bit that was never set
  does not even make the set open a place for itself), and the range checks (a range given backwards, a negative index, all
  `E_INDEX_OUT_OF_BOUNDS_EXCEPTION`). **An easy place to write wrong**: COMO's `NewBitSet()`
  is Java's `BitSet(0)` (size 0 at birth), not `BitSet()` (born with room for 64 bits) —
  the two differ in `size()`, and the reference values were taken separately.
- **`CCharacter`**: `Digit`, `ForDigit`, `GetNumericValue`
  (including the line "a non-integer numeric value answers -2" in `GetNumericValueImpl`), the three case conversions,
  `Compare`, `HashCode`, the three questions of code-point category, `IsMirrored`. All the same as Java.
- **`ToString` of `CVector` (3 cases this round, all green)**: a self-reference is rendered as `(this Collection)`
  without recursion, `[]`, and an element that is null — the same as java/util/AbstractCollection.java. Along the way
  `AbstractMap::ToString` was also read through. Both the key and the value have `(this Map)`. That is right too.
- **The old API of `CVector` (this round the source was read against Java; no separate case was written)**: `CopyInto` (an array that is too narrow, duly
  `E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION`), `EnsureCapacity` (`mModCount++` only when >0,
  the same as Java), `Grow` (use it when `capacityIncrement > 0`, otherwise double), `SetSize` (growing fills null,
  shrinking clears the tail, a negative is rejected), the index boundaries of `Get/Set/InsertElementAt/RemoveElementAt`,
  the `fromIndex` check of `IndexOf`/`LastIndexOf`, `CloneImpl` (copy up to
  `mElementCount` and `mModCount = 0`), `SubList` (`Collections::CreateSynchronizedList`),
  the same as java/util/Vector.java one by one — this layer was moved from Java.
- **`CStack`** (verified this round): all 7 Android methods are covered by the existing 11 cases. `search` answers
  `size - lastIndexOf`. `peek`/`pop` of an empty stack answer `E_EMPTY_STACK_EXCEPTION`, the same as Java.
- **The iterator of `CLinkedList` (this round the source was read against it)**: `ListItr::Set` called without `Next`/`Previous`
  answers `E_ILLEGAL_STATE_EXCEPTION` (and it is checked before the concurrent modification, the same order as Java).
  `Previous` at the end answers `E_NO_SUCH_ELEMENT_EXCEPTION`. When `mNext` is null, `Add`
  does `LinkLast`, otherwise `LinkBefore` (and `mExpectedModCount++`). The two walks of `mNext` after `Remove`.
  `DescendingIterator` uses `ListItr(size)`, and `HasNext`=`HasPrevious`,
  `Next`=`Previous`, and `Remove` is passed through — line by line the same as java/util/LinkedList.java.

- **`CLinkedList`**: the twelve questions of an empty table were answered right — `getFirst`/`getLast`/`element`/
  `removeFirst`/`removeLast`/`pop` answer `E_NO_SUCH_ELEMENT_EXCEPTION`,
  `peek*`/`poll*` answer NOERROR and give "none". The boundary between an element index (`Get`/`Set`/
  `Remove(index)`, 0..size-1) and a position index (`Add(index,obj)`, 0..size)
  is also right.

- **`CHashtable`** (6 cases this round, all green, recorded one by one): a self-referential `ToString` is rendered as
  `(this Map)` without recursion. `GetHashCode` equals the sum of the hashes of the pairs (the out-parameter is `Long&`, which differs from Java's
  int, but the identity holds the same way). The table itself as a key, the key set as a value, and the two tables as each other's key and value, then deleted,
  can all be answered (**note: when a table is a key, what it hashes to depends on what it holds** — take it as a key first,
  then put something in, and it can no longer be found. Java is the same). `values.remove(o)` really deletes that pair from the table
  (`ValueCollection` has no `Remove` override, and falls to the iterator default of `AbstractCollection::Remove`,
  and the measured semantics agree). `keySet.remove` is passed through and answers false the second time. The `keySet` iterator
  `Remove` without `Next` → `E_ILLEGAL_STATE_EXCEPTION`, `Next` after the walk is finished →
  `E_NO_SUCH_ELEMENT_EXCEPTION`, and two `Remove`s in a row → ISE.
- **`CHashMap`** (9 cases this round, all green, and mutation was checked): a self-referential `ToString` is rendered as
  `(this Map)` without recursion. `GetHashCode` equals the sum, over the pairs, of "the hash of the key ∧ the hash of the value" (HARMONY-403,
  that definition; `Node::GetHashCode` is at `HashMap.cpp:788`). `Remove` hands the old value back. When the
  key is absent it hands null back and that is not an error. A null key and `Integer(0)` in the same bucket do not disturb each other. `values()`
  view: `Contains`/`Remove` pass through to the table (`Values` has no `Remove` override, and takes `AbstractCollection`'s
  default implementation; measured, they agree). The `entrySet`s of two tables with the same contents are equal, and one extra pair makes them unequal. A pair whose value is null
  can also be deleted from `entrySet` by "key and value together" (the matchValue branch of `RemoveNode`, for a
  null value, judges the same as Java). After `PutAll` of thirty thousand pairs, all of them can be got back. When a table is built from another table, a null
  key and a null value are both there.
- **`CLinkedHashMap`** (4 cases this round, all green): a null key and `Integer(0)` in the same bucket do not disturb each other
  (this area had zero coverage before). `entrySet.remove(a pair)` can delete when **the key is null and it matches by value**,
  and does not move when the value does not match. After an access-order table of 100 items has the even items read, the new traversal is indeed odds first and then evens. The clone of an access-order
  table keeps its own order, and a later read in either table does not pull the other.
- **`CLinkedHashMap`, 3718 lines of Java reference values, the same one by one (1 case newly added this round)**: the reference oracle is
  the base of the fourteenth machine (`and15`). Not a single character had to be changed — the nine java.util classes copied in for `CHashSet` in batch 36
  already include `LinkedHashMap.java` (the tree node of `HashMap` grows on an entry of
  `LinkedHashMap`). Compared with the `HashMap` machine there are only two more things: **the question "the eldest pair"
  ** (in Java it is the first item of a walk; on this side it is `ILinkedHashMap::GetEldest`) and **the `get`
  operation** (on the kind of table ordered "by the order in which it was asked", one read is one access, and that pair is moved to
  the end). **The group "the hash does not fold the high half" turns red on the `HashMap` machine, and is an equivalent mutation on this machine** —
  folding the high half only changes the bucket, and everything this table asks walks the linked list or sums the pairs, which has nothing to do with the bucket. 12 mutation groups,
  9 turned red + 2 segmentation faults + 1 equivalent (`/home/xilong/hd8t/tmp/mut59.py`). See
  `docs/libcore/jsr166_tests_migration.md` §6.26.
- **`CTreeSet`**: `Equals`/`GetHashCode` are inherited from `AbstractSet`, the same as Java — a set
  is equal only when **the sizes are the same** and **it contains every element of the other**, and the stored order is not asked (this is the opposite of a linked list,
  whose order is everything). The hash is the **sum** of the hashes of the elements, starting at 0, and an empty set answers 0 — note that this differs from
  a linked list's "starts at 1, an empty table answers 1". The numbers of the two containers are each right.
- **`CTreeMap`**: the Constructor of a submap used to read the member `mHoldRef`, which was never assigned
  (the parameter `holdRef` was unused the whole way) to decide whether to hold the parent map — **already fixed in §5.5**,
  by adding `mHoldRef = holdRef;`. The members of the same batch also have no default initial value, so if this constructor
  rejects in the middle, none of them get written — that is exactly what the previous round's §5.4 made no longer dangerous, after it was watched more tightly.
- **`CVector`**: `Equals` agrees line by line with `AbstractList.equals` (Android lines 512-527)
  — compared element by element, and the other side is only required to be a List. `GetHashCode` accumulates inside 32 bits by
  `31*hash + e.hashCode()` and then widens to `Long`, the same as `AbstractList.hashCode`.
  The cases include the cross-class check "a Vector and an ArrayList holding the same elements are equal and have the same hash",
  which is exactly the one that can catch "compared as classes rather than as elements". Still not covered: `Clone` and `ToString`
  — their signatures are not on `IVector` (they have to go through `IObject`). Not done this round.

- **The windows (views) of `CTreeMap`**: the way the four `Abs*` are taken agrees with Java line by line -- if the near endpoint is included
  then `GetCeilingEntry` is used, and if not then `GetHigherEntry`; if the far endpoint is included then `GetFloorEntry` is used,
  and if not then `GetLowerEntry`. Taking the first and the last goes through `SubLowest` / `SubHighest` (the version **inside the range**,
  not of the whole map), so the pair `Poll` takes out of a window is the one inside the range, and it does not mistakenly delete one outside the range.
  The order of the judgments in `NextEntry` also follows Java: first look at whether there is a next, then look at a concurrent modification. This round added four
  behavior cases that walk it: the walk order of the four "endpoint included or not" combinations, the open path on the unbounded side (there is no range endpoint
  to stop at here, and it relies entirely on the internal unbounded sentinel), the seventeen questions of an empty range, and the effect on the parent map when taking from a window.

- **`CLinkedList`: the whole port was checked method by method against Android's 49 cases. All are covered, and all are right.**
  `addAll` first takes a snapshot with `c->ToArray()` and then hangs the nodes (the same decision as Java's
  `Object[] a = c.toArray()`), so **adding itself to itself** is safe:
  if it read while adding, every one that was hung on would become the next one to be copied, and there would be no end. What this round added is exactly this case
  (one element in, one element added, two in all). The earlier coverage reached appending, inserting at a stated index,
  an empty collection, and null, and missed only adding itself. The judgment order of the three of the list iterator, `Remove` / `Set` / `Add`,
  also agrees with Java (`Remove` checks concurrency first and then whether there was a previous step; `Set` is the other way around).
  In the constructor of `DescendingIterator`, `Integer index;` is given no initial value, and the answer of `GetSize` is thrown away
  — but a constructor has nowhere to report an error code, and `GetSize` only takes `mSize` and always answers NOERROR,
  **there is no situation that can catch it, and it is not passed off as a defect**.

- **`CDecimalFormat`: the rules of the four digit counts were checked sentence by sentence against `java/text/DecimalFormat`. All are right.**
  What was checked is these three things: the clamp `Math.min(Math.max(0, value), MAXIMUM)`, and when the low limit is higher than the high limit
  **raise the high limit** (rather than reject or ignore), and when the high limit is lower than the low limit **lower the low limit**. These three rules, here and in
  Java lines 1243 through 1290, correspond sentence by sentence. `MAXIMUM_INTEGER_DIGITS` and
  `MAXIMUM_FRACTION_DIGITS`, following `java/text/DecimalFormat:1717`, are `Integer.MAX_VALUE`,
  **not** 309 and 340 — the latter are another pair of constants passed to the `NumberFormat` underneath
  (`DOUBLE_INTEGER_DIGITS` / `DOUBLE_FRACTION_DIGITS`). The two groups of constants are three lines apart in that file,
  and only one of the groups is passed downward. The case added this round is exactly the one that pins these three, together with that upper bound, so that later nobody
  "changes it smaller in passing".
  Formatting and parsing themselves delegate heavily to ICU (`NativeDecimalFormat`). There is not much room to structure it. What remains mainly depends on
  the arrangement of those 75 Android cases.

- **`CFile`: the path questions were checked sentence by sentence against `java/io/File.java` and `java/io/UnixFileSystem.java`**
  -- the layers of branches of `getName` / `getParent` that borrow `lastIndexOf` and `prefixLength`, `PrefixLength`
  (an empty path is 0, and if the first character is a separator then 1), and, most important, `Normalize`, are all copied line by line. And before a question,
  `File(String)` first passes through `fs.normalize`. Its rules are only two: consecutive separators keep only one,
  and the one at the end is removed (it is not removed when the whole path is only one separator). So `/tmp/a/`, before anyone asks it for its parent,
  has long been cut down to `/tmp/a`. This round the path-shape table of the existing cases was filled from six to eleven. What was added is exactly
  the three shapes that need those two normalization rules to be answered right: a trailing slash, a double slash, and an empty path.
  The disk side (create, delete, list a directory) is almost uncovered. It is still the largest blank area of this component.

### 6.1 An expectation I once wrote wrong this round (recorded so it is not repeated)

The assertion `getNumericValue('T') == -1`. COMO answers 29. **The expectation was wrong, not the implementation.**
The text of `java/lang/Character.java`: the uppercase, lowercase, and **fullwidth** forms of the letters A-Z take values
10 through 35, and it says plainly "this is independent of the Unicode specification" (Unicode does not assign numeric values to these characters).
In the same table I myself also asserted `z`→35 and `F`→15, which contradicts the other. It was corrected to 29, and in passing the
fullwidth letters (`U+FF2A`/`U+FF4A` → 19) were added — that is exactly a check of COMO's fullwidth special case.


The second of the same kind this round: I asserted **reverse order** for `headMap(9, true).NavigableKeySet()`. What COMO answers
is the order 0 through 9, and I almost went to change the implementation. This time the source was checked first. `java/util/TreeMap` writes plainly:

    public NavigableSet<K> descendingKeySet() {
        return descendingMap().navigableKeySet();
    }

If `navigableKeySet()` were itself reverse order, this method would have no reason to exist. **So what is wrong is my expectation**:
ask `NavigableKeySet` for order, and ask `DescendingKeySet` for reverse order. The two are now asserted as a pair.

All four times fell on the same fault: **assume first, then go change the implementation**. The rule is written down as follows -- whenever an assertion is to be made that "some
thing should have some order, or be some value", **first read that rule in the source of `java/util`, `java/text`, and `java/io`,
and then write**. And the whole path has to be read downward from the constructor: whether construction processes anything, and what the side effect of the first is when two
setters are called in a row. All four times it was stopped this way. All four times what was stopped was me, not the
implementation -- this itself already says the grade of this batch of ports.


The third of the same kind this round. I asserted "when the maximum integer digits are set to 1, the minimum integer digits should be pulled down to 1 along with them". COMO answers 0.
Pushing through `java/text/DecimalFormat:1243-1249` shows it is **a side effect I myself failed to count**: the case's
earlier sentence `SetMaximumIntegerDigits(-5)` has already clamped the high limit to 0, and along with that pulled the low limit brought by the pattern from 1
down to 0. When the high limit is later set to 1, `0 > 1` does not hold, and there is no need to pull again. **The implementation's 0 is the one that is right.**

Also nearly misjudged in the same batch are the two upper-bound constants above. So far all three times fell on the same fault, so the rule below
has to be written a bit more rigidly than before.


The fourth this round, and more worth writing down than the first three: I read the rules of `getParent` / `getName` quite accurately,
and asserted `/tmp/a` for `/tmp/a/`. COMO answers `/tmp`. **What is wrong is still me** — I read that rule itself
right, and missed the **step before it**: when `File(String)` is constructed it first calls `fs.normalize`, and the path has already
been cut short there. The first three times missed a side effect between setters. This time missed the processing at construction. The same root.

**The rule therefore has to be tightened one more layer: reading only the one method to be asserted is not reliable. The whole path has to be read downward from the constructor**
(construction → normalize → take the value), and only then is the expectation written.


### 6.2 The instance side of the five wrapper classes (this round)

The static batch (ParseXxx/ToString/BitCount/Decode/ValueOf and the rest) was migrated in earlier rounds. On the instance side, up to this round, there were only loose assertions of the kind "put 42 in and take it out and it is still 42". This round migrates those instance methods from harmony's `IntegerTest`/`LongTest`/`ByteTest`/`ShortTest`/`BooleanTest` (`test_byteValue`, `test_shortValue`, `test_intValue`, `test_longValue`, `test_floatValue`, `test_doubleValue`, `test_toString`, `test_hashCode`, `test_equalsLjava_lang_Object`, `test_compareTo`). 3 cases per class (Boolean has no Number conversion, so 2 cases):

- **`EveryConversionOfEveryValue`**: a table the JDK printed — 11 integers / 8 longs / 5 bytes / 7 shorts. Each value is asked the six conversions plus the text. `Float`/`Double` are compared as **bit patterns** (`Float.floatToRawIntBits`/`Double.doubleToRawLongBits`), because a decimal approximation cannot be trusted. The table has both widenings that keep the number and narrowings that do not: 65535 narrowed to byte is -1, 2147483647 narrowed to short is also -1, and taking `Long.MIN_VALUE` as int is 0.
- **`TheHashItAnswersIsTheOneJavaAnswers`**: the hash is not "some number or other". For Integer/Byte/Short it is the number the box holds; for Long it is **the high half folded into the low half** (so `Long(-1)` answers **0**, and `Long(1<<32)` answers **1**); Boolean is the two numbers 1231 (true) / 1237 (false), not the value it holds. Existing cases have only ever asserted "the same value has the same hash", and have never pinned which number it is.
- **`ABoxOfAnotherKindIsNotTheSameBox`**: `Integer(1)` does not equal `Long(1)` — the JDK answers false for every pair among these seven combinations. The comparison half is the contract difference already registered in §8.1 (Java answers ClassCastException; the contract here answers "less"). **Assert according to the contract, and say so. The expectation is not changed to follow Java.**

**Conclusion: green both before and after the change. No defect was caught this round.** The instance side of the five boxes is the same as the JDK, value by value. Checked, and still not migrated: `test_ConstructorLjava_lang_String` (`new Integer("0x1")`/`"9.2"`/`""`/null all require NumberFormatException) — COMO's boxes have no constructor that builds from a string, so there is nothing to migrate from; the three `getInteger` cases read system properties, and do not apply.

**Seven mutation groups (proof that these new assertions bite).** Each group changes one place in the implementation, rebuilds libcore, and runs the five binaries:

| Mutation | Cases that turned red |
|---|---|
| `CInteger::GetHashCode` gives 1 extra | `IntegerTest.TheHashItAnswersIsTheOneJavaAnswers` |
| `CLong::GetHashCode` does not fold the high half | `LongTest.TheHashItAnswersIsTheOneJavaAnswers`, `TestEqualsAndHashCode` |
| `CInteger::ByteValue` clamps instead of truncating bitwise | `IntegerTest.EveryConversionOfEveryValue`, `TestValueAndConversions` |
| `CBoolean::GetHashCode` swaps the two values | `BooleanTest.TheHashItAnswersIsTheOneJavaAnswers` |
| `CInteger::Equals` also answers equal for a box of another kind | `IntegerTest.ABoxOfAnotherKindIsNotTheSameBox`, `TestEqualsAndHashCode` |
| `CByte::IntegerValue` drops the sign (-128 becomes 128) | `ByteTest.EveryConversionOfEveryValue`, `TestBoundaryValues` |
| `CShort::GetHashCode` always answers 0 | `ShortTest.TheHashItAnswersIsTheOneJavaAnswers`, `TestEqualsAndHashCode` |

**One existing case changed along the way (this has to be disclosed)**: in `TestEqualsAndHashCode`, two `object->GetHashCode(...)` calls sit one after the other. The second ought to ask the other box of the same value (`twinObject`), but what it asks is still itself — so the assertion "the same value has the same hash" is empty. The same copy error is in six files (integer/long/byte/short/float/double). This round they were all changed to ask `twinObject`.


### 6.3 Equality, hash, and the value-by-value comparison of CURI (this round)

Migrated from harmony's `URITest`: `test_getAuthority`, `test_getFragment`, `test_getHost`, `test_getPath`, `test_getPort`, `test_getQuery`, `test_getScheme`, `test_getSchemeSpecificPart`, `test_getUserInfo`, `test_isAbsolute`, `test_isOpaque`, `test_toString`, `test_normalize`, `test_resolve`, `test_relativize`, `test_compareTo`, `test_equalsLjava_lang_Object`, `test_hashCode`. 8 cases (13 → 21):

- **`EveryComponentOfEveryKindOfIdentifier`**: 52 legal identifiers × 11 components, not one of them off. The table deliberately separates "this component is absent (the JDK answers null)" from "this component is present but empty" — `String` cannot tell them apart, so the table records the former as `nullptr`. Another 21 spellings the JDK refuses (`"//"`, `"foo:"`, `"foo:#f"` look legal and are not).
- **`TheNormalFormOfEveryPath`**, 29 lines: **an escaped dot is not a dot** (`%2E%2E` is left as it is), and when there is nothing in front of `..` to cancel, it stays there.
- **`ResolveAgainstEveryKindOfBase`**, 75 lines: bases fall into five kinds, "one with a path / one with a fragment / one with no path / a relative one / an opaque one", and the opaque kind resolves nothing.
- **`RelativizeAgainstEveryKindOfBase`**, 20 lines.
- **`TheOrderOfEveryPair`**: the comparison sign of 13×13 = 169 pairs (the whole matrix written out).
- **`TwoIdentifiersWrittenTheSameWayAreTheSameIdentifier`**, 35 pairs: scheme and host name are case-insensitive, path / query / fragment are taken as written, an absent port differs from every port, and **the two hex digits of a percent-escape are case-insensitive** (`%2f` and `%2F` are the same). What is compared is **the raw form**, not the decoded one.
- **`TheHashItAnswersIsTheOneJavaAnswers`**, 23 numbers, exactly the number Android answers.

**The reference values are taken from Android's copy of `java.net.URI`, not from the desktop JDK** (this matters; they are not changed to follow the desktop JDK): `/home/xilong/hd8t/tmp/jprobe/and/java/net/URI.java` was copied out of Android 8's libcore. Paired with a 20-line stand-in for `sun.nio.cs.ThreadLocalCoders`, it compiles and runs on its own, and `A16.java` drives it to print the tables above. Of the 94 resolve/relativize lines, the two answer **21 differently**, and COMO and Android are the same on every line:

| Situation | Android (= COMO) | Desktop JDK 17 |
|---|---|---|
| A reference with no path (`""` / `"?y"` / `"?q#f"` / `"?"`) | keeps the whole path of the base, and keeps the base's when the child brings no question | drops the last segment of the base path (`http://a/b/c/`) |
| The reference's path is absolute (`"/./g"` / `"/../g"`) | still removes the dots (`http://a/g`) | left as it is (`http://a/./g`) |
| The base has no path (`"http://a" + "g"`) | `http://ag` (`resolvePath` has no branch that "adds a /") | `http://a/g` |
| relativize (`"http://host/a/b"` against `"http://host/a/bc"`) | `bc` (the base path is cut to before the last /) | the whole child (`http://host/a/bc`) |

All four of these carry an `Android-changed` / `additional path from the RFC 3986 RI` comment in the Android source. They are places where it differs from OpenJDK **on purpose**, and COMO moved these comments across character for character. Wherever the two disagree, the table writes Android's answer, and the test file says so at the top.

**Two places fixed this round**

1. **`Relativize` answers wrong when an empty path is taken as the base**: inside `cp.StartsWith(bp)`, when `bp` is the empty string, COMO's `StartsWith` is `IndexOf(prefix) == 0`, and `IndexOf("")` answers -1 — an empty prefix is never treated as a prefix, so relativizing `http://host` against `http://host/a` hands the whole child back, while Android answers `/a`. Changed so an empty prefix is let through (a path that has nothing is a prefix of every path).
2. **`CURI` has no `Equals` / `GetHashCode` at all**: the `Object` ones are **pointer equality** and **a hash of the address**, while both of `java.net.URI` are computed by value. Filled in from the Android source: components are compared in raw form, percent-escapes are compared and hashed in a fixed case, scheme and host name are case-insensitive, the port is counted in as `1949 × port`, and the string hash is computed as Java's `31*h + c` (a non-BMP character is split into two, as Java's surrogate pair).

**Seven mutation groups (proof that these new assertions bite).** Each group changes one place in the implementation, rebuilds libcore, and runs `testURI`:

| Mutation | Cases that turned red |
|---|---|
| relativize goes back to "an empty path does not count as a prefix" | `RelativizeAgainstEveryKindOfBase` |
| `Equals` degenerates to pointer equality | `TwoIdentifiersWrittenTheSameWayAreTheSameIdentifier` |
| the port's multiplier in the hash is one short | `TheHashItAnswersIsTheOneJavaAnswers` |
| an absent port answers 0 rather than -1 | `EveryComponentOfEveryKindOfIdentifier`, `TestAuthorityVariants`, `TestIPv4Address` |
| `Normalize` does nothing | `TheNormalFormOfEveryPath`, `TestNormalize` |
| resolve drops that one RFC 3986 line | `ResolveAgainstEveryKindOfBase`, `TestResolve` |
| the host name is made case-sensitive when comparing | `TheOrderOfEveryPair`, `TestCompareTo` |

**Still cannot be migrated (no counterpart on the interface)**: `getRawXxx` (the seven components that take the raw form), `toASCIIString`, `parseServerAuthority`, `toURL`, the three `create(...)`, `Serializable` — `IURI` has none of them, so there is nothing to migrate from.



### 6.4 The value-by-value comparison of CMessageFormat with Android's MessageFormat (this round)

Migrated from harmony's `MessageFormatTest`: `test_applyPattern`, `test_format`, `test_parse`, `test_parseObject`, `test_setFormat`, `test_setFormatByArgumentIndex`, `test_getFormats`, `test_getFormatsByArgumentIndex`, `test_toPattern`, `test_equals`, `test_hashCode`, and the three `test_Constructor`. **9 cases (22 → 31)**:

- **`EveryPatternWritesWhatTheJavaOneWrites`**, 33 lines: number / long / double / text / empty, the same placeholder appearing three times, date and time (1234567890000 on `yyyy-MM-dd` is 2009-02-14), the three landing points of choice, percent and currency, and **the four ways of writing a single quote** (`a''b` → `a'b`, `'{'{0}'}'` → `{1}`, `Don't` → `Dont` (a lone single quote is eaten), `'{0}'` left as it is).
- **`ThePatternAndWhatIsHeldForEachPlaceComeBackAsJavaPutsThem`**, 16 patterns × `toPattern` / `getFormats` / `getFormatsByArgumentIndex`: the latter two **are not the same thing** — `{0}; {0}; {0}` has three places and only one value, so `getFormats` answers 3 and `getFormatsByArgumentIndex` answers 1; `a''b` and `noargs` both answer 0.
- **`WhatIsReadOutOfATextIsWhatTheJavaOneReads`**, 12 lines: what is read through an ordinary placeholder is **text**, what is read through a number placeholder is a `Long`, and what is read through a choice is **the number sitting just above that line** (`many` reads back as 1.0000000000000002, not 1); text that cannot be read is answered `E_PARSE_EXCEPTION` by the `Parse` that carries no position.
- **`TheReadingStopsAndStartsWhereTheJavaOneStopsAndStarts`**, 12 lines: which character it stops on after reading, where `errorIndex` lands when it cannot read, and **what is handed back when it cannot read is "the array that is not there"** (the contract written in `IMessageFormat.cdl`; it is not said by the error code).
- **`APlaceIsGivenItsWayOfWritingByItsPlace`**, 4 lines / **`APlaceIsGivenItsWayOfWritingByTheThingItIsGiven`**, 3 lines: the text written after a choice is put into some place / some value.
- **`TwoWorkingsOfOnePatternAreTheSameWorking`**, 7 pairs of `equals`; **`TheNumberOfAWorkingIsTheOneTheJavaOneAnswers`**, 7 hashes (including that defect in §5.16).
- **`WhatIsNoPatternAtAllIsRefused`**, 9 lines: an unclosed `{0`, a kind of writing that does not exist `{0,foobar}`, and a number before the first `{-1}` are all refused; **a lone right brace, and a choice with only one number (`{0,choice,1}`), are accepted** — this is Java's behavior, not COMO's.

**Reference oracle (the second one, following the method of §6.3)**: `/home/xilong/hd8t/tmp/jprobe/and2/java/text/MessageFormat.java` was copied out of Android 8's libcore. Change four places and `javac` compiles it on its own (easier to compile than the URI one; `MessageFormat` has zero non-JDK dependencies): `package` is changed to `and.java.text` and three imports are added; Android's own `new ArrayIndexOutOfBoundsException(int,int)` is changed to the one-argument form; `Format`'s four `createAttributedCharacterIterator` helpers are private methods the JDK cannot see, and were copied in from Android's `Format.java` (the array version of that constructor is not public; reflection `setAccessible(true)` is used); `ParsePosition`'s `index` / `errorIndex` are package-private fields, changed to four getters/setters. The run needs `--add-opens java.base/java.text=ALL-UNNAMED`. `M23.java` drives it to print `m23.txt`, and `append_mf.py` reads that and generates the tables above.

**Three pitfalls (all stepped in this round)**:

1. `CChoiceFormat::New` **has to ask `IID_IFormat`**: asking `IID_IChoiceFormat` and putting the result into `AutoPtr<IFormat>` gets another face, and `mChoiceLimits` / `mChoiceFormats` are empty (what is written is wrong, and every line waits 15 seconds for nothing on `CzmqRecvMsg timed out`). What COMO's own `MessageFormat.cpp` uses is `IID_IFormat`.
2. **"Cannot be read" is what the `Parse` that carries a position says, not what the one without a position says**: when `{0}` reads `""`, `parse(text)` throws `ParseException` (the position stays at 0), while `parse(text, pos)` **does hand something over** — an array holding an empty string, and the position also stays at 0. COMO agrees with Java; my first version treated the two as one thing, and the expectation it wrote was wrong.
3. The `toPattern` of patterns such as `{0,number,#.##}` / `{0,number,#,##}` is answered by **DecimalFormat itself**, and has nothing to do with MessageFormat (COMO's DecimalFormat and Android's answer these two lines differently) — these two patterns were deleted from the reference table. They are not charged to MessageFormat.

**Seven mutation groups (proof that these new assertions bite).** Each group changes one place in the implementation, rebuilds libcore, and runs `testMessageFormat` (script `/home/xilong/hd8t/tmp/mut23.sh`; all turned red):

| Mutation | Cases that turned red |
|---|---|
| the hash is changed back to `String`'s own number | `TheNumberOfAWorkingIsTheOneTheJavaOneAnswers` |
| `SetFormat` puts nothing in | `APlaceIsGivenItsWayOfWritingByItsPlace` |
| `SetFormatByArgumentIndex` puts nothing in | `APlaceIsGivenItsWayOfWritingByTheThingItIsGiven` (and 1 more case with it) |
| `GetFormatsByArgumentIndex` counts by place rather than by value | `ThePatternAndWhatIsHeldForEachPlaceComeBackAsJavaPutsThem` |
| when `Parse` cannot read, it hands back an array that "is there" | `TheReadingStopsAndStartsWhereTheJavaOneStopsAndStarts` |
| `Equals` does not ask the number | `TwoWorkingsOfOnePatternAreTheSameWorking` |
| `ToPattern`'s placeholders are opened and not closed | `ThePatternAndWhatIsHeldForEachPlaceComeBackAsJavaPutsThem` (and 5 more cases with it) |

**Still not migrated**: the static `MessageFormat.format(String, Object...)` (COMO's CDL interface has no static members), `clone` and serialization (`ICloneable` / `ISerializable` are not connected on this class yet), and the group of assertions `formatToCharacterIterator` makes about the attribute table (COMO's `IAttributedCharacterIterator` surface is smaller than Java's).


### 6.5 The value-by-value comparison of CUUID with Android's java.util.UUID (this round)

Migrated from harmony's `UUIDTest`: `test_fromString`, `test_fromString_LString_Exception`, `test_nameUUIDFromBytes`, `test_randomUUID`, `test_toString`, `test_version`, `test_variant`, `test_timestamp`, `test_clockSequence`, `test_node`, `test_compareTo`, `test_hashCode`, `test_equalsObject`. **7 cases (12 → 19)**:

- **`WhatATextIsReadAsIsWhatTheJavaOneReadsItAs`**, 36 texts: one that is accepted answers what it looks like written back, and what each half is; one that is refused answers `E_ILLEGAL_ARGUMENT_EXCEPTION`. One more: a text that is itself absent answers `E_NULL_POINTER_EXCEPTION` (Java answers NullPointerException). See §5.17.
- **`TheNumberMadeOfANameIsTheOneTheJavaOneMakes`**, 12 names (one with no bytes, one with one byte, one long enough to cross a block, a Chinese one, and harmony's sixteen bytes) → the UUID pinned on after MD5 (version 3, Leach-Salz). The two halves are the same, bit by bit — COMO's MD5 is the copy written in `UUID.cpp` itself, and it is worth keeping value by value.
- **`WhatEveryNumberHoldsOfTheMomentItWasMade`**, 31 numbers: the moment / the clock sequence / the node; the 20 that are not time-based (the version is not 1) all three answer `E_UNSUPPORTED_OPERATION_EXCEPTION` (Java throws UnsupportedOperationException).
- **`TheTextOfEveryNumberOfEveryKind`**, 31: what is written is those 36 characters, and reading it back is still the same number.
- **`TheNumberOfEveryNumberIsTheOneTheJavaOneAnswers`**, 31 hashes: the two halves folded together, wrapping as Java's int does, so a negative is as common as a positive.
- **`TheOrderOfEveryPairOfNumbers`**, 12×12 = 144 pairs: the high half is compared first, and the low half only when they tie, and both halves are compared as numbers that **may be negative**.
- **`WhichOfTheseNumbersAreTheSameNumber`**, 144 pairs of `equals`, plus the two lines "compared with something that does not exist" and "compared with something that is not a UUID".

**The third Android reference oracle**: `libcore/ojluni/src/main/java/java/util/UUID.java` **imports only `java.security.*`**. Change the package name and `javac` compiles it directly (less work than the one in §6.4; not one line of adaptation), and `/home/xilong/hd8t/tmp/jprobe/U24.java` prints `u24.txt`. `append_uuid.py` reads it and generates the tables above.

**One existing assertion was changed (recorded here)**: `TestFromStringOfInvalidForms` originally asserted that `"1-1-1-1-1"`, `38400000-8cf0-11bd-b23e-10b96e4ef00` (35 characters), `38400000-8cf0-11bd-b23e-10b96e4ef00d0` (37 characters), and `384000008-cf0-11bd-b23e-10b96e4ef00d` are all "invalid spellings", and that is exactly the shape of the defect in §5.17. These four were changed, along with the implementation, to Java's answer (accepted, written back as `00000001-0001-0001-0001-000000000001` and so on), and the comments were changed along with them.

**Eight mutation groups (proof that these new assertions bite).** Each group changes one place in the implementation, rebuilds libcore, and runs `testUUID` (script `/home/xilong/hd8t/tmp/mut24.sh`; all turned red):

| Mutation | Cases that turned red |
|---|---|
| a number in a segment past Long can still be read | `WhatATextIsReadAsIsWhatTheJavaOneReadsItAs` |
| an empty segment at the end is counted in | same as above |
| the second segment is shifted one bit to the left | same as above (and `TestFromString`, `TestFromStringOfInvalidForms` with it) |
| the last segment is put into the previous segment's place | same as above |
| `ToString` cuts the fourth group at the wrong place | `TheTextOfEveryNumberOfEveryKind` (and 5 cases with it) |
| the hash folds only the low half | `TheNumberOfEveryNumberIsTheOneTheJavaOneAnswers` |
| `Variant` takes one bit too many | `WhatEveryNumberHoldsOfTheMomentItWasMade` (and 3 cases with it) |
| one of MD5's initial words is changed | `TheNumberMadeOfANameIsTheOneTheJavaOneMakes` (and 2 cases with it) |

The ninth group, "change the `|` that joins segments into `+`", **does not turn red**: no segment in the table is wide enough to overlap the previous segment's bits, and the two operators answer the same result on these numbers. So it was replaced by the third one above. **When a mutation does not turn red, first consider whether this place had no observable difference to begin with. It is not taken straight away as the cases not being written enough.**

**Still not migrated**: the two serialization cases (`ISerializable` is not connected on this class yet). `CompareTo` given something that is not a UUID answers `E_ILLEGAL_ARGUMENT_EXCEPTION` here, while Java's signature accepts only `UUID` (it is stopped at compile time), so this line has no corresponding Java answer to compare with.


### 6.6 The value-by-value comparison of CVector with Android's java.util.Vector (this round)

Migrated from harmony's `VectorTest` (61 methods): `test_add*`, `test_addElement*`, `test_capacity`, `test_clear`, `test_contains*`, `test_copyInto`, `test_elementAtI`, `test_ensureCapacityI`, `test_equals*`, `test_firstElement`, `test_lastElement`, `test_getI`, `test_hashCode`, `test_indexOf*`, `test_insertElementAt*`, `test_isEmpty`, `test_lastIndexOf*`, `test_remove*`, `test_removeAll*`, `test_removeElement*`, `test_set*`, `test_setElementAt*`, `test_setSizeI`, `test_size`, `test_subListII`, `test_toArray`, `test_toString`, `test_trimToSize`, `test_clone`. **7 cases (19 → 26)**:

- **`TheRoomBehindTheLineIsTheOneTheJavaOneMakes`**, 143 lines: the capacity brought at construction and the increment, doubling when there is no increment, the capacity it is told to make, the capacity handed back, and the length it is told to have.
- **`WhatEveryOperationLeavesBehindIsWhatTheJavaOneLeaves`**, 530 lines: 106 operations × 5 lines (an empty one, one with one element, one with three, one with three and a hole in the middle, one with five). Each is set against what Java gives for "what it hands back / how long it is afterwards / what it is written as afterwards"; the ones that are refused are set against the name after `!`.
- **`WhatEveryLineIsWrittenAsAndHashedInto`**, 8 lines: the text and the hash (`31*h +` the element's own hash, wrapping as Java's int does).
- **`WhichLinesAreTheSameLine`**, 49 pairs: against another vector, against a list that is not a vector, plus the two lines "against something that is not there" and "against something that is not a line".
- **`WhatTheWindowOnTheLineHolds`**, 9 lines: what is inside the window, and what is answered when either end is not a position, or the two ends are written backwards.
- **`WhatBreaksTheWindowOnTheLine`**, 19 lines: which kind of change breaks the window (including `trimToSize` and `ensureCapacity`, the two that only ask the capacity), and which kind does not break it (rewriting an element that is already there).
- **`WhatIsCopiedOutOfTheLine`**, 20 lines: the length and contents of `toArray()`, and `copyInto` into arrays of four widths (one that is too narrow is not filled in part; it is refused outright).

**The fourth Android reference oracle**: `libcore/ojluni/src/main/java/java/util/Vector.java` imports only `java.util.function.*`. Change the package name and it compiles — only one place has to be touched: the two-argument form `Collections.synchronizedList(subList, this)` is not public, and is changed to the one-argument form (nothing visible from the outside differs). `V25.java` and `append_vector.py` are in /home/xilong/hd8t/tmp/jprobe/ and /home/xilong/hd8t/tmp/.

**Two pitfalls (stepped in this round; both wasted time)**: (1) the collection constructed and handed to `addAll` and the like **has to be caught with an AutoPtr** — `CollectionOf` was written `return ICollection::Probe(list);`, and that ArrayList is gone as soon as the function returns, the elements inside go with it, and what is left on the line is a dangling pointer (what prints is 0). (2) The letters in the table have to be replaced by numbers **as a whole stretch**: the `addAll` column holds a stretch of spec ("x,y"), not one element. Replacing per element becomes `atoi("x") = 0`, and the whole line answers 0.

**Two existing assertions were changed (recorded here)**: `SubList(3, 2)` of `TestASubListIsAViewOfTheList` was changed from `E_INDEX_OUT_OF_BOUNDS_EXCEPTION` to `E_ILLEGAL_ARGUMENT_EXCEPTION`; `IndexOf(BoxInt(0), -1, index)` of `TestAnElementIsFoundFromAPlaceTheCallerStates` was changed from `E_INDEX_OUT_OF_BOUNDS_EXCEPTION` to `E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION`. What these two originally asserted is exactly the shape of the two defects in §5.20.

**Seven mutation groups** (script `/home/xilong/hd8t/tmp/mut25.sh`; each group changes one place in the implementation, rebuilds libcore, and runs `testVector`; all turned red):

| Mutation | Cases that turned red |
|---|---|
| `AddAll` does not record the change it made | `WhatBreaksTheWindowOnTheLine` (and 2 cases with it) |
| `Grow` no longer doubles when there is no increment | `TheRoomBehindTheLineIsTheOneTheJavaOneMakes` (and 4 cases with it) |
| `SubList` accepts the two ends written backwards | `WhatTheWindowOnTheLineHolds` (and 4 cases with it) |
| `IndexOf` answers the line's out-of-bounds rather than the table's out-of-bounds | `WhatEveryOperationLeavesBehind...` (and 4 cases with it) |
| `InsertElementAt` moves one short | same as above (and 4 cases with it) |
| `AbstractCollection::ToString` goes and asks an iterator that does not exist | a real crash (rc=139) |
| the synchronized wrapper again pays no attention to what the one behind it says | a real crash (rc=139) |

**Still not migrated**: `setSize(-1)` — harmony's `test_setSizeI` asserts that it throws ArrayIndexOutOfBoundsException, and COMO also refuses (the existing `TestTheRoomBehindTheList` asserts it). **Android 8's own implementation (ojluni's `Vector.setSize`) does not look at a negative at all**, and leaves the length as -1. Android's own test and its own current implementation contradict each other on this line. There is no single reference value to copy, so the table does not take it. The `toArray(T[])` line (fill the array the caller gave, and write null in the positions left over) has no counterpart on COMO's interface surface — `IVector::ToArray` has only the two forms "hand over an array" and "hand over an array by interface" — and is not taken either.


### 6.7 The value-by-value comparison of CChoiceFormat with Android's java.text.ChoiceFormat (this round)

Migrated from harmony's `ChoiceFormatTest` (16 methods), the part covering `test_applyPattern`, `test_toPattern`, `test_formatD`, `test_formatL`, `test_parse`, `test_nextDoubleD`, `test_nextDoubleDZ`, `test_previousDoubleD`, `test_equals`, `test_hashCode`, `test_clone`, `test_setChoices`, `test_getLimits`, `test_getFormats`. **8 cases (11 → 19)**:

- **`WhatEveryPatternIsReadAsAndWrittenBackAs`**, 31 lines: which limits it is read as, which stretches of text, and which stretch of text it is written back as (including the 33-stretch one — `applyPattern` starts by giving only thirty places, and has to grow by itself when there are more).
- **`WhatANumberWithAPointInItIsWrittenAs`**, 520 lines: 26 patterns × 20 numbers (the one that is not a number, positive and negative infinity, positive and negative zero, the smallest positive, the largest, the start of the boundary band, …).
- **`WhatAWholeNumberIsWrittenAs`**, 234 lines: 26 patterns × 9 integers.
- **`WhatATextIsReadBackAs`**, 342 lines: which limit is read back, where the position stops after reading, and which digit is wrong when it cannot be read (start 0 and start 1, once each).
- **`TheNumbersThatStandNextToTheOneGiven`**, 25 lines: `nextDouble` / `previousDouble` / and the two-argument form that walks whichever side it is told to walk.
- **`WhichWorkingsAreTheSameWorking`**, 676 pairs: 26 patterns compared with each other, pair by pair.
- **`TheNumberOfAWorking`**, 26 lines: the hash.
- **`ACopyOfAWorkingIsTheSameWorking`**, 26 lines: whether the copy is the same working, and whether what is written back is the same.

**The fifth Android reference oracle**: `libcore/ojluni/src/main/java/java/text/ChoiceFormat.java` imports only `java.io.*` and `java.util.Arrays`. Change the package name and it compiles — only `ParsePosition`'s `index` / `errorIndex` are package-private fields, changed to the four `get/set` calls (the same pitfall as the MessageFormat machine). `C26.java` and `and5/` are in /home/xilong/hd8t/tmp/jprobe/, and `append_cf.py` reads `c26.txt` and generates these eight cases.

**Numbers are written as bits throughout** (the hex of `Double.doubleToLongBits`, lowercase with no leading zeros on both sides). What is compared is the same number, not the same stretch of text — if `Double.toString` differs by a hair on the two sides, it dyes the whole table red.

**The interface surface filled in along the way**: `nextDouble` / `previousDouble` are static methods in Java. COMO's interface has no static members (see §7, item 6). This round, following that method, created a `Class` interface under `como::text::ChoiceFormatStatic`, served by `CChoiceFormat` together with the rest: `NextDouble(d)`, `NextDouble(d, positive)`, `PreviousDouble(d)`. The implementations of the three methods were already in `ChoiceFormat.cpp` (`toPattern` has been using them all along). The outside simply could not reach them.

**Nine mutation groups** (script `/home/xilong/hd8t/tmp/mut26.sh`; each group changes one place in the implementation, rebuilds libcore, and runs `testChoiceFormat`; all turned red):

| Mutation | Cases that turned red |
|---|---|
| `Format` asks the number as another face | `WhatANumberWithAPointInItIsWrittenAs` (and 2 cases with it) |
| `ApplyPattern` does not recognize the infinity with a minus sign | a real crash (rc=139); see that entry in §5.22 |
| `ToPattern` cannot write the infinity with a minus sign | `WhatEveryPatternIsReadAsAndWrittenBackAs` (and 4 cases with it) |
| the hash is changed back to this library's own | `TheNumberOfAWorking` (and 2 cases with it) |
| `NextDouble` does not ask the sign of the number it is given | the 25-line case (and 6 cases with it) |
| `NextDouble` pays no attention to "nothing at all" | same as above (and 12 cases with it) |
| `ApplyPattern` accepts limits that do not ascend | `WhatEveryPatternIsReadAsAndWrittenBackAs` (and 4 cases with it) |
| `ToPattern` picks "the rounder one" the other way round | same as above (and 8 cases with it) |
| `Parse` no longer records the place it got the farthest | `WhatATextIsReadBackAs` (and 4 cases with it) |

**Still not migrated**: the tolerance, after `setChoices`, of `format` toward a disordered "limits do not ascend" (Java says plainly *results of formatting will be incorrect*, which is not a reference value that can be asserted); ChoiceFormat's serialization (that `InvalidObjectException` of `readObject`); the half of the `format(Object, ...)` branch where `NumberFormat` / `Date` are forwarded to (`Format(Object)` on the `IFormat` surface was not touched this round).

### 6.8 The value-by-value comparison of CProperties with Android's java.util.Properties (this round)

**The sixth reference oracle**: `libcore/ojluni/src/main/java/java/util/Properties.java` depends on `XMLUtils` in the same package only for `loadFromXML` / `storeToXML`. Delete those two methods, change the package name, and `javac` compiles it (`/home/xilong/hd8t/tmp/jprobe/and6/`; probe `P27.java` → `p27.txt`, 256 lines). COMO's two methods go by the other road, `XMLUtils::Save` / `Load`, and were not touched this round.

13 cases (testProperties 31 → 44), all table-driven: `WhatEveryTextIsReadAs` and `WhatEveryTextOfAReaderIsReadAs` (40 texts each for the byte stream and the character stream: comment lines, continuation lines, `\uXXXX`, the three separators `=` `:` and space, whitespace at the start and end of a line), `WhatStoreWritesOutToAWriter` / `ToAStream`, `WhatSaveWritesOut`, `WhatAHeadingIsWrittenAs` (13 kinds of comment), `WhatIsAnsweredForAKey` and `...WhenACallerAsksForItsOwn` (including the default-value chain and "the default is empty"), `WhatSettingAPairAnswersWith`, `WhatTheNamesOfTheSettingsAre`, `WhatTheNamesOfTheSettingsWhoseValuesAreStringsAre`, `WhatAListingWritesOutToAPrintStream` / `...PrintWriter`.

**Java facts checked line by line** (used again when writing tests of the same kind):

- When writing to a Writer, characters are written as they are (Chinese is written as Chinese). When writing to an OutputStream, they are written as ISO-8859-1 — `escapeUnicode` is turned on only on the branch that writes bytes, so Chinese becomes `\u4E2D\u6587`, 20 lines on the two sides together. `save` and `store(OutputStream)` are the same, byte by byte.
- Text written out **always ends with a newline**, so Java's `split("\n", -1)` cuts out one more empty string than "split on newlines"; the empty string that sits first in the expectation is not a slip of the pen.
- The date line is written after the comment (it is there even when the comment is null). The shape is `#` + three letters + a space + three letters + a space + a two-digit day; both sides replace that shape with `#<date>` and then compare.
- `\n` and `\r` inside a comment are **real newlines** (and the next line is given a `#`), `\t` is a real tab, and a backslash is not escaped; only a character > U+00FF is written as `\uXXXX`.
- `getProperty` answers null when it cannot find it; the branch with a default answers null even for "the default itself is null".
- `propertyNames` hands back the names on the default-value chain as well. `stringPropertyNames` hands back only those whose name and value are both strings — a pair whose value is not a string counts for neither.
- `store` / `save` / `list` of a value that is not a string, and `setProperty(k, null)`, see §5.24.

**Three pitfalls stepped in this round**: (1) the second parameter of `String::Substring(charStart, charEnd)` is **where it stops** (that one not included), not "how many" — writing it by length silently gets an empty string. The symptom is that the keys are all there and the values are all empty. (2) `CStringWriter` has to be constructed by `IID_IStringWriter`, then taken with `IWriter::Probe` and handed to `Store`; constructing it by another interface and using it as an `IWriter` calls onto another table, and the process is gone on the spot. (3) In the reference table "none" is written `~`, while Java's `String.valueOf(null)` writes `null` — that column has to go through `ans()` once, otherwise a whole column of expectations is shifted.

### 6.9 The value-by-value comparison of CPrintStream with Android's java.io.PrintStream (this round)

**The seventh reference oracle**: `libcore/ojluni/src/main/java/java/io/PrintStream.java` imports only `java.util.Formatter`, `java.util.Locale`, and `java.nio.charset.*`. Change the package name and it compiles — only two places have to be touched: the sentence in `BufferedWriter` that takes `line.separator` uses `sun.security.action.GetPropertyAction` (changed to `System.getProperty`), and it wants an `OutputStreamWriter` in the same package (the real one depends on `sun.nio.cs.StreamEncoder`, which cannot be pulled out) — a 40-line stand-in was written: it accumulates the characters it receives, and on `flushBuffer()` encodes them to bytes by the charset and hands them to the stream underneath; only `flush()` flushes that stream along with them. That is exactly the shape of the encoder. Directory `/home/xilong/hd8t/tmp/jprobe/and8/`, probe `PS28.java` → `ps28.txt` (172 lines: 58 prints, 58 printlns, 26 autoFlush lines, 15 charset lines, 6 lines after close, 7 append lines).

5 cases (testPrintStream 16 → 21, and one more case was renamed without changing the count): `WhatEveryValueIsPrintedAs` and `WhatEveryValueIsPrintedOnALineOfItsOwnAs` (58 values: boolean, characters including Chinese and a tab and a newline, both ends of integer and long, 0/NaN/positive and negative Infinity/-0.0/1.0E10 of float and double, string, empty string, a String that is not there and an Object that is not there, a character array), `WhenAStreamThatIsToldToFlushItselfDoes` (26 lines: a stream with a 64-byte buffer stands in front of the sink, and every time one thing is done the size of the sink is recorded — nothing can reach the sink except what was flushed out), `WhatIsWrittenAfterTheStreamIsClosed`, `WhatAppendingAdds`.

**Java facts checked line by line** (used again when writing tests of the same kind):
- Every value of `print` and `println` is the same as Java, character for character. Floating point is the `Float.toString` / `Double.toString` family (including `NaN`, `Infinity`, `-Infinity`, `-0.0`, `1.0E10`).
- When autoFlush is on, **every write of text flushes**, not "flush only when the string contains a newline": the bytes of the text come back to the stream underneath from `write(byte[], off, len)`, and that flushes according to autoFlush. `write(int)` flushes only when that byte is a newline — the two are different, and the table has both.
- Writing again after close: not a single byte is written, and from then on `checkError()` answers true (`flush()` also counts as one write).
- `append(nothing at all)` writes the four characters `null`, not writing nothing.

**A hole of Android's own copy (it is not on the COMO side; COMO is not changed to match it)**: its private constructor `private PrintStream(boolean autoFlush, OutputStream out, Charset charset)` accepts the charset and does not put it into a field, so what `new PrintStream(sink, false, "ISO-8859-1")` writes is still the process's default encoding — all 15 charset lines in the reference table are this shape (three names answer the same string of bytes). Desktop Java and COMO both go by the name (a character ISO-8859-1 cannot hold answers `3f`), so these 15 lines did not enter the cases. They are only recorded here.

**One that was not migrated**: `printf` / `format`. The reference values have to go through `java.util.Formatter`, and Android's Formatter cannot pull out `libcore.icu.*` and `sun.misc.*`; taking the desktop JDK's Formatter as the reference values, it is not the same thing as COMO's `CFormatter`, and mixed together it cannot be told whether some difference is PrintStream's or Formatter's.

**10 mutation groups, all turned red** (script `/home/xilong/hd8t/tmp/mut28.sh`): the autoFlush stretch is removed, changed to always flush, changed to a full flush, `write(int)` does not flush on a newline, `write(byte[])` does not flush, append writes nothing when it meets something that is not there, true and false swap places, the line ending is written some other way, a failed write is not remembered, and closed is still treated as open.

### 6.10 The value-by-value comparison of CPrintWriter with Android's java.io.PrintWriter (this round)

**The eighth reference oracle**: the imports of `libcore/ojluni/src/main/java/java/io/PrintWriter.java` are all `java.*` (`java.util.*`, `java.nio.charset.*`). Change the package name and add the family it uses from `java.io.*` (`Writer`, `PrintStream`, `OutputStream`, `OutputStreamWriter`, `BufferedWriter`, `IOException`, `InterruptedIOException`), and it compiles — only one place has to be touched: the sentence that takes `line.separator` uses `sun.security.action.GetPropertyAction` (changed to `System.getProperty`). Directory `/home/xilong/hd8t/tmp/jprobe/and9/`, probe `PS29.java` → `ps29.txt` (181 lines: 71 prints, 71 printlns, 2 autoFlush lines, 2 lines built on a stream, 9 lines after close, 12 append lines, 14 refused lines).

7 cases (testPrintWriter 12 → 19): `WhatEveryValueIsPrintedAs` and `WhatEveryValueIsPrintedOnALineOfItsOwnAs` (71 values: boolean, characters including Chinese and a tab and a newline, both ends of integer and long, 0/NaN/positive and negative Infinity/-0.0/1.0E10 of float and double, string, empty string, a String that is not there and an Object that is not there, a character array), `WhenAWriterThatIsToldToFlushItselfDoes` (a buffered writer stands in front of the sink, and every time one thing is done the size of the sink is recorded), `WhatAWriterBuiltOnAStreamPushesThrough` (the writer built on a stream: the text has to come out of the buffer first, then out of the writer that turns text into bytes, before one byte stands in the stream), `WhatIsWrittenAfterTheWriterIsClosed`, `WhatAppendingAdds`, `WhatIsRefusedRatherThanWritten` (see §5.26).

**Java facts checked line by line** (used again when writing tests of the same kind):
- **autoFlush governs only "the line it printed"**: `println` flushes at the end of the line, and `print`, `write`, and `append` never flush — not even when what was written in is a newline. This is the opposite of `PrintStream` (the family in §5.25: there, every write of text flushes, and `write(int)` flushes only on a newline).
- `checkError()` flushes once itself: when autoFlush is off, asking it whether there is an error pushes out what was accumulated.
- Writing again after close: not a single character is written, and from then on `checkError()` answers true (`flush()` also counts as one write).
- `append(nothing at all)` writes the four characters `null`; when csq is not there inside `append(csq, start, end)`, `null` is taken as that sequence and then cut (`(1, 4)` hands back `ull`).
- The writer built on a stream: when autoFlush is on, one line reaches the stream and the rest do not; when it is off, even what is before `checkError()` is still in the buffer.
- Every value of `print` / `println` is the same as Java, character for character. Floating point is the `Float.toString` / `Double.toString` family (including `NaN`, `Infinity`, `-Infinity`, `-0.0`, `1.0E10`).

**One that was not migrated**: `printf` / `format`, for the same reason as PrintStream in §6.9 — the reference values have to go through `java.util.Formatter`, and Android's copy cannot pull out `libcore.icu.*`; taking the desktop JDK's Formatter as the reference values, it is not the same thing as COMO's `CFormatter`.

**10 mutation groups, all turned red** (script `/home/xilong/hd8t/tmp/mut29.py`): an array that is not there is not refused, a text that is not there is not refused, each of array and text does not refuse "the stretch that is not inside", when a one-line array is not there the separator is written anyway, the last stretch is counted one long, the end of the line does not flush, an array is asked for as 0 of them, asking the error does not flush, and a text that is not there is written as nothing at all.

### 6.11 The value-by-value comparison of CDate and CStack with Android's source (this round)

**The ninth reference oracle**: after `libcore/ojluni/src/main/java/java/util/Date.java` changes its package name, only three places are left — add `import java.util.{Locale,TimeZone,Calendar,GregorianCalendar}` (the same package did not have to write them before), `TimeZone.getDefaultRef()` is package-private and is changed to `getDefault()`, and two Android-only `GregorianCalendar` places: `new GregorianCalendar(long)` is changed to "construct it and then `setTimeInMillis`", and `DEFAULT_GREGORIAN_CUTOVER` is changed to its literal `-12219292800000`. **The whole `sun.util.calendar` set it depends on (7 files) is copied over and the package name is changed, and that is enough.** Nothing else has to be changed. Directory `/home/xilong/hd8t/tmp/jprobe/and11/`, probe `D30.java` → `d30.txt` (174 lines: FIELDS 36 / SETTERS 72 / TOSTRING 36 / TOGMT 12 / COMPARE 6 / HASH 12). `toLocaleString()` cannot be got — it calls `DateFormat` to format, and the JDK's `DateFormat` recognizes only its own `java.util.Date`, not the one whose package was changed.

**The tenth (the smallest one)**: `java/util/Stack.java` and the `Vector.java` it extends, with the package name changed, compile (that Vector copy was stood up in batch 25). Directory `and10/`, probe `S30.java` → `s30.txt` (14 stretches, one question and one answer).

**Neither class caught a defect** (testDate 9→15 cases, testStack 11→12 cases, all green; 12 mutation groups and 10 mutation groups, all turned red). Java facts checked line by line (used again when writing tests of the same kind):
- Those eight "obsolete" fields of `Date`: `getYear` counts from 1900, `getMonth` counts from 0, `getDay` counts from Sunday, and `getTimezoneOffset` is a minute count "negative means east" — three time zones × twelve moments all line up.
- Changing one field (`setYear` and the rest) first unpacks the fields into a moment by **the time zone of that moment** and then changes it, so a result that lands on a boundary such as a leap day is determined too; `setMonth(12)` advances a year, and `setMonth(-1)` goes back a year.
- `toString` is `EEE MMM dd HH:mm:ss zzz yyyy`, and `toGMTString` is `d MMM yyyy HH:mm:ss GMT` (no day of the week, no time-zone name); both are written by **the time zone of that moment** (`toGMTString` switches to Greenwich first).
- The hash is the high half and the low half of that moment, exclusive-or'd; `before` / `after` / `equals` look only at the moment.
- `Stack`: `push` hands back the one that was pushed; `peek` looks at the top and does not move it; `pop` takes the top and takes it away; `search` counts from the top, starting at 1, and answers -1 when it is not in the stack; `peek` / `pop` of an empty stack throw `EmptyStackException`; **`null` can be pushed in** (`toString` writes `[null]`, and `search(null)` counts as usual too).

**Two differences are not at the date layer** (the reference oracle showed them; see §8.6 and §8.7): the old local time of Asia/Shanghai before 1901, and that short time-zone name inside `toString`. The corresponding lines did not come into the table. The reason is written in the comments of the test file.

**Not migrated**: `Date.UTC` and the static `Date.parse` — COMO's interface has no static members (the same kind as §7); `compareTo` — `IDate` does not involve `IComparable` (the `COMPARE` line in the table compares only before/after/equals/hash); `toLocaleString` — the reference oracle itself cannot get it (see above).


### 6.12 The value-by-value comparison of CSimpleTimeZone with Android's java.util.SimpleTimeZone (this round)

**The eleventh reference oracle (the most valuable one this round: bring the whole `sun.util.calendar` set along and it can be stood up)**: `libcore/ojluni/src/main/java/java/util/{SimpleTimeZone,TimeZone}.java` and the whole `sun.util.calendar` set (7 files) have their package names changed (`and13.java.util` / `and13.sun.util.calendar`, because `java.base` occupies the original name). The four outside dependencies `TimeZone.java` refers to — `libcore.icu.TimeZoneNames`, `libcore.io.IoUtils`, `libcore.util.ZoneInfoDB`, `org.apache.harmony...TimezoneGetter` — each get a stub whose method body is `throw new UnsupportedOperationException`, and that is enough: they are reached only by `getDisplayName` / `getTimeZone` / `getAvailableIDs` / `getDefault`, and the probe does not ask these. Four more places in the source: `GregorianCalendar.DEFAULT_GREGORIAN_CUTOVER` is changed to the literal `-12219292800000`, `TimeZone.NO_TIMEZONE` is changed to `(java.util.TimeZone) null`, `GregorianCalendar.AD/BC/CE` is changed to `1/0/1`, and `android.icu.util.TimeZone.clearCachedDefault()` is deleted. Directory `/home/xilong/hd8t/tmp/jprobe/and13/`, probe `Z31.java` → `z31.txt` (806 lines: ZONE 17 / Q 766 / X 23).

**How it was asked**: seventeen zones (one with no rules; the three constructors of eight, nine, and eleven parameters; `DOW_GE_DOM`, `DOW_LE_DOM`, and the last weekday of the month; a start time given as standard time and as UTC; the southern-hemisphere kind where "the start is later than the end"; one filled in afterwards with `SetStartRule`; one whose `setStartYear` has not arrived yet). Each zone is asked: what it says of itself (`useDaylightTime` / `observesDaylightTime` / `getRawOffset` / `getDSTSavings` / `getID`), `getOffset(long)` and `inDaylightTime(Date)` at twelve moments, the same twelve moments asked again with `getOffset(era,year,month,day,dow,ms)`, **the two transition moments themselves and the millisecond before each** (on the reference-oracle side, the year 2000 is scanned by the hour and then bisected down to the millisecond; it does not depend on how the COMO side computes it), plus 24 lines of `hasSameRules` pair by pair; and another 23 lines of "this is not a rule" (month 12 and -1, day 32 and -32, time -1 and 86400001, `dstSavings` 0 and -1, weekday 8, the 32nd of the month, …) asking whether it answers `IllegalArgumentException`.

**Java facts checked line by line (used again when writing tests of the same kind)**:
- The day of `DOW_IN_MONTH` is "which one" (2 = the second Sunday), and a negative is the last one of the month; the dayOfWeek passed for `DOW_GE_DOM` and `DOW_LE_DOM` is negative.
- The three ways of saying the start time: `WALL_TIME` (the default) subtracts rawOffset in `getStart`, and in `getEnd` subtracts rawOffset **and then also subtracts dstSavings**; `STANDARD_TIME` subtracts only rawOffset; `UTC_TIME` subtracts none.
- The `ms` inside `getOffset(era,year,month,day,dow,ms)` is **wall time**, while the number of `getOffset(long)` is UTC — so the two ways of asking "2000-03-12 03:00" do not answer the same thing (wall time answers daylight saving, UTC answers standard time).
- The instant of switching over **counts** as daylight saving (`time >= start`), and the instant of switching back **does not** (`time < end`). In this library the two are each kept by the cache of `GetOffsets` and by that same sentence of `GetOffset(cal,cdate,year,time)` itself. **Changing only one place in a mutation is filled back in by the other (that is an equivalent mutation, not the cases being written short).** Only changing both places together turns red.
- "Whether there is daylight saving" and "whether this moment is inside daylight saving" are two things: `useDaylightTime` and `observesDaylightTime` look only at whether there is a rule (this library's two answer the same boolean), and `getDSTSavings` answers 0 when there is no rule.
- Before `startYear` there is no daylight saving at all (`getOffset(long)` included), so `InDaylightTime` always answers false.

**Not migrated**: those lines in `SimpleTimeZoneTest` that reason backwards from `GregorianCalendar` (they need `CGregorianCalendar` and `SimpleTimeZone` exercised together, and belong to another class); `clone` and serialization (`ICloneable` / `ISerializable` are not connected).

### 6.13 The value-by-value comparison of CGregorianCalendar with Android's java.util.GregorianCalendar (this round)

**The twelfth reference oracle (grown out of the eleventh)**: two more classes are added inside `and13` — `java/util/Calendar.java` (the parent of `GregorianCalendar`) and `java/util/GregorianCalendar.java` — with the package name changed, plus three stubs and two deletions:
- `libcore.icu.LocaleData`: only `setWeekCountData` is reachable (every Calendar asks, as soon as it comes in, which day a week starts on and how many days the first week has at least), so it **has to give numbers rather than throw**. The stub gives them by CLDR: US/CA/JP/KR/CN/TW/BR/MX/IN are Sunday + 1 day, and the rest are Monday + 4 days. This library's `Calendar::SetWeekCountData` goes through icu4c (`cal->getFirstDayOfWeek()` at `ICU.cpp:1156`). Five locales (en_US / fr_FR / zh_CN / ja_JP / en_GB) were asked one by one, and the two sides agree.
- `sun.util.locale.provider.CalendarDataUtility`: rewritten as the class of the same name under `and13.stub` (the JDK has this package, and building it oneself collides with the module). It is reached only by `getDisplayName(s)`, and those names live in ICU. The stub throws throughout, and the probe never asks.
- `libcore.util.ZoneInfo`: `GregorianCalendar` has two places `if (tz instanceof ZoneInfo)`. The stub has to `extends and13.java.util.TimeZone` (the copy that was brought over; otherwise the types do not match). It is never instantiated, so the instanceof at those two places is always false, and what is taken is the ordinary `TimeZone` branch.
- `java.util.TimeZone` inside those ten `sun.util.calendar` files has to be changed to `and13.java.util.TimeZone` along with them — the eleventh used only `NO_TIMEZONE` (which is null), so it did not show, and here a real time zone has to be handed to the calendar before it is hit. The two `(java.util.TimeZone) null` places in `SimpleTimeZone` are changed along with them.
- `toZonedDateTime()`, `from(ZonedDateTime)` (they need the JDK's `ZoneId`/`Instant`, and this machine's `TimeZone` is the copy that was brought over) and `Calendar.toInstant()` are deleted.
- `IoUtils.readFileAsString` is changed from "throw" to answering `"GMT"`: that is what `TimeZone.getDefaultRef()` reads, so **this machine's default time zone is always GMT**, and it does not change with the host; whichever time zone the probe wants, it hands to the calendar itself (`TimeZone.getTimeZone` goes and looks up the host's time-zone database, and the two sides differ there).

**How it was asked (4076 lines)**: seven constructors (time zone only / time zone + locale / year-month-day / year-month-day hour-minute / year-month-day hour-minute-second / the default time zone / the default time zone + locale) build 15 base calendars. Each is asked seventeen fields, the moment, and each field's `getActualMaximum` / `getActualMinimum` / `getGreatestMinimum` / `getLeastMaximum` / `getMaximum` / `getMinimum` (including both sides of the reform day in 1582, and moving the reform day to after 1600); `add` and `roll` on fifteen fields, seven amounts each (two kinds of `roll(field, up)`), plus the same set just before and just after the instant of the reform; leap years of twenty years (asked once each before and after the reform); the wide and narrow bounds of nine fields at eight base points; `before` / `after` at five moments, `getWeekYear` / `getWeeksInWeekYear`, field by field after `clone`, `equals` and `compareTo` for five pairs; `clear` and `isSet`; and the refusal of an out-of-range field (`-1`, `17`, `20`) under both the lenient and the strict tone.

**Two pitfalls**: (1) **A constructor given only a time zone (or given nothing) leaves the calendar at "now"** — `set(y,m,d)` first and then asking the minute and the second mixes this host's wall clock into the answer. The probe says `setTimeInMillis(0)` once, right after construction, and **this sentence has to be written into the spec** (the side under test says it the same way). Otherwise the reference moment and the implementation's moment each differ by one wall clock. (2) The range check of `getActualMaximum` on an out-of-range field **is not in `GregorianCalendar.cpp:1045`** — the refusal comes from the `Calendar::Get` / `Calendar::GetLeastMaximum` layer. Changing the former place is an equivalent mutation. Changing `Calendar.cpp` is what turns red.

**No defect was caught**: 4076 lines the same, one by one. Of 13 mutation groups, 12 turned red; the one left is "`Clear(field)` does not clear `mFields[field]`" — that one is recomputed afterwards, and cannot be seen to begin with.

**Not migrated (not a defect; this layer cannot judge it)**: `hashCode` (both sides are the object's own hash, and there is nothing computed by value to compare), `toString` (the formats are not the same to begin with), and the **moment** of the two constructors that are given only the default time zone (the reference-oracle side is always GMT, this library takes the host's time zone, and only fields are asked, not the moment). See §8.9.
### 6.14 The value-by-value comparison of CArrayList with Android's java.util.ArrayList (this round)

**The thirteenth reference oracle**: `libcore/ojluni/src/main/java/java/util/ArrayList.java`, with the package name changed (`and14.java.util`) and `import java.util.*;` added, compiles; but `ArrayList`'s inner class `Sublist` has to touch `AbstractList`'s protected `modCount` and `removeRange`, so `AbstractList.java` and `AbstractCollection.java` are copied in and the package name is changed along with them. Directory `/home/xilong/hd8t/tmp/jprobe/and14/`, probe `A33.java` → `a33.txt`.

**How it was asked (4860 lines)**: after three constructions (no argument / a capacity given / from a collection), a string of operations is walked (`add(i,v)`, `set`, `remove(i)`, `remove(o)`, `addAll(i,c)`, `addAll(c)`, `clear`, `trimToSize`, `ensureCapacity`, `retainAll`, `removeAll`), then a `subList` window is opened and the same string is done on the window, and an iterator and a list iterator each walk once (`next` / `previous` / `add` / `set` / `remove`). After every string it asks: the text, the size, whether it is empty, the hash, getting by index, a forward search and a backward search, whether it contains, `toArray`, item by item after `clone`, the three ways of comparing `equals`, and the window's own set of the same.

**4794 lines landed in the cases**: the whole family of 66 `toArray(T[])` lines (`ta2:`) is dropped — `IList` has no overload "fill this array I gave you" (COMO always makes a new one). It is not a difference; there is no counterpart. The generator `/home/xilong/hd8t/tmp/append_al.py` compiles the whole table into `AL_ROWS`, and one table-driven case, `WhatEveryLineSaysAndDoesIsWhatTheJavaOneSaysAndDoes`, replays it line by line.

**One name difference recorded (not a defect; see §8.10)**: what Java answers on an out-of-bounds is `ArrayIndexOutOfBoundsException`, and COMO answers `E_INDEX_OUT_OF_BOUNDS_EXCEPTION` (`IndexOutOfBoundsException`). The former is a subclass of the latter. What is refused is the same thing, so the comparison treats the two names as the same — the `alike` lines in the case say so. The implementation is not changed so that "the wording matches Java".

**Defects caught**: two places, see §5.28 ((a) the window drops the answer of the hand underneath and therefore crashes the process; (b) the two ends written backwards answer the wrong family).

**Three pitfalls**: (1) `say(ArrayList<Object>)` in the probe cannot receive the view `subList` hands back (it is an inner class). The parameter has to be changed to `List<Object>`; `remove(Object)` and `remove(int)` are still ambiguous on `List<Object>`, so it has to be written `remove((Object) v)`. (2) Do not invent the `indexOf(o, from)` family — Java's `List` does not have it, and the probe itself throws `ArrayIndexOutOfBoundsException` first (the two columns `idx2:` / `lidx2:` that my first version added came from exactly this, and have been deleted). (3) In the generator, `aai:0,7,8` has to be cut at **the first comma** (index 0, collection 7,8). Splitting the whole stretch on commas puts in only the first element.

**12 mutation groups, all turned red** (`/home/xilong/hd8t/tmp/mut33.py`): a start later than the end still counts as reaching too far, a window that cannot hand over a walk still answers that it can, what is inserted moves only one place / only the first is put in, neither the walk nor the window asks any more whether it has been changed, the iterator is allowed to change even before it has walked, a search starts from the second, the array handed over is one short, after one is taken away the ones behind do not move down, the window's size is computed from the hand underneath, and leaving room no longer counts as one change. No equivalent mutation.

### 6.15 The value-by-value comparison of CTreeSet with Android's java.util.TreeSet (this round)

**The fourteenth reference oracle**: `libcore/ojluni/src/main/java/java/util/TreeSet.java`, with the package name changed (`and15.java.util`) and `import java.util.*;` added, compiles; but underneath it is `TreeMap`, and `TreeMap` needs `AbstractMap`, and `TreeSet` needs `AbstractSet` and `AbstractCollection`, so these five files are copied in and the package name is changed — after the change `javac` passes in one go, and there is not one non-`java.` import to stand in for. Directory `/home/xilong/hd8t/tmp/jprobe/and15/`, probe `TS34.java` → `ts34.txt` (**5251** lines of Q, all of them landed in the cases).

**How it was asked**: after three openings (an empty table, add one by one, from a collection), a string of operations is walked (add / addAll / remove / removeAll / retainAll / clear / pollFirst / pollLast), then a window is opened (`headSet` in two forms, `tailSet` in two forms, `subSet` in two forms, `descendingSet`, and a window opening a window again), and the same string is done on the window. After every string it asks the text, the size, whether it is empty, the hash, `first` / `last`, `toArray`, one walk forward and one walk backward, `equals` of itself, and, for each of the six values 0/1/2/3/5/9, `contains` / `ceiling` / `floor` / `higher` / `lower`; the string that opened a window asks these again on the window. Another family, "do one more operation" (`do:`), records what it hands back or the name it was refused with, including the null-key kinds.

**Defects caught**: two places, see §5.29 — (a) `AbstractCollection::AddAll` drops `Add`'s answer (so the batch the window puts in does not say so even when it is out of bounds); (b) asking a null key on an empty table answers NPE.

**Three pitfalls**: (1) The `true` / `false` an operation **hands back is not a failure** — `add` and `remove` each hand back a Boolean; treating them as "refused" stops the whole string of operations at the first step (my first version had all 55 specs cut down to one step; the symptom is "every table has only the bit at the start"). Only `!Xxx` is a refusal. (2) **`String::ValueOf` recognizes only `Char` and `Array<Char>`**. Handing it an `Integer` silently treats it as a code point — 0 comes out as an empty string, and 3 comes out as an invisible control character. The symptom is "the whole table is red, and there is nothing after `got=`". Numbers all go through `String::Format("%d", ...)` (Long goes through `"%lld"`). (3) In the generator, writing `st.view = out;` **outside** the if/else overwrites the view the two-argument `subSet` branch handed back with empty — the symptom is `vstr` answering `!UnknownAsk`, while `do:pf` gets the first of the whole table (not the first of the window), which at a glance looks like the implementation's window computed wrong.

**12 mutation groups, all turned red** (`/home/xilong/hd8t/tmp/mut34.py`): when the one being put in is refused, this batch is still carried out according to the answer; the question about a null key refuses before the walk; the window's start is not included / the end is included; headSet's end is included; tailSet's start is not included; the reversed one is no longer reversed; ceiling answers strictly greater / floor answers strictly less; handing over the smallest is changed to handing over the largest (and the reverse); the smallest is answered as the largest. No equivalent mutation.

### 6.16 The value-by-value comparison of CTreeMap with Android's java.util.TreeMap (this round)

**The fifteenth reference oracle: the same base as the fourteenth (§6.15's TreeSet)** — under `and15/java/util/` there are already the four files with the package name changed, `TreeMap.java`, `AbstractMap.java`, `AbstractSet.java`, and `AbstractCollection.java`. `TreeSet` grows on `TreeMap`, so this machine **does not change a single character**. Probe `TM35.java` → `tm35.txt` (**9542** lines of Q).

**How it was asked**: after three openings (an empty table, put one by one, putAll from another table), a string of operations is walked (put / putIfAbsent / remove / clear / putAll / pollFirstEntry / pollLastEntry, including changing a key's value to "not there"), then a window is opened (`headMap` in two forms, `tailMap` in two forms, `subMap` in two forms, `descendingMap`, and a window opening a window again), and the same string is done on the window. After every string it asks the text, the size, whether it is empty, the hash, `firstKey` / `lastKey` / `firstEntry` / `lastEntry`, the text of each of `keySet` / `values` / `entrySet`, one walk of `entrySet` asking key and value pair by pair, `descendingKeySet`, `equals` of itself, and, for each of the six values 0/1/2/3/5/9, `get` / `containsKey` / `ceilingEntry` / `ceilingKey` / `floorEntry` / `floorKey` / `higherEntry` / `higherKey` / `lowerEntry` / `lowerKey` / `containsValue`; the string that opened a window asks these again on the window. Another family, "do one more operation" (`do:`), records what it hands back or the name it was refused with, including the null-key kinds.

**8578 lines landed in the cases** (964 dropped: `IMap` has no `GetOrDefault` / `Replace` / `Remove(key, value)`, so the 434 questions of `god:` and the 5 specs that contain `rp` / `rp2` / `rm2` operations (530 lines) have no counterpart as a whole family — not a difference; there is nothing that can be asked).

**Result: 8578 lines the same, one by one. No defect was caught.**

**One of the same family confirmed in passing (worth a note)**: what batch 34 fixed is `AbstractCollection::AddAll` dropping `Add`'s answer (so the batch the window puts in does not say so even when it is out of bounds). The corresponding `AbstractMap::PutAll` on the table side **already is** `FAIL_RETURN(Put(key, value))` (`AbstractMap.cpp`), so "putAll a 3 into `headMap(3)`" is `IllegalArgumentException`, and the two sides agree — the family `col:1,2,3,4,5;mk:hm:3;do:pal:2,3` in the reference table is what keeps it.

**Three pitfalls**: (1) **`String(op, colon - op)` takes the stretch "before" the colon**, not "up to the colon", so the tag of `get:0` is `get` and `get:` cannot be got; the asks on the batch-34 machine carry no colon, so it did not show. All 6136 falsely red lines of the first version are this. (2) In the reference values an entry is written `k=v`, while Java's `Map.Entry.toString()` is string concatenation, and a `null` value is written `null` — the probe's own `sayEntry` has to go through `say()` the same way `esit` does (writing `~`). Otherwise one table has two spellings, and four lines are falsely red. (3) **A base question starting with `v` is treated as "ask the window"** (on this machine I use the `v` prefix for a window). The `values` question was first called `vs`, and was taken as `v` + `s` → unknown; renamed `allv`.

**14 mutation groups, all turned red** (`/home/xilong/hd8t/tmp/mut35.py`): the window's start is not included / the end is included, headMap's end is included, tailMap's start is not included, the reversed table is no longer reversed, ceilingKey answers strictly greater / floorKey answers strictly less / higherKey answers greater-or-equal / lowerKey answers less-or-equal, handing over the smallest pair is changed to handing over the largest (and the reverse), the smallest key is answered as the largest, asking whether this value is present compares keys, and asking a key hands that key back.

**Two "equivalent mutations" recorded** (changed and not red, and not the cases being written short): the last constructor argument of `new DescendingSubMap()` inside `TreeMap::DescendingMap` is `holdRef` (whether to hold a reference), not "whether reversed"; reversal is fixed by the walk of each of the two classes `AscendingSubMap` / `DescendingSubMap`, and `DescendingSubMap`'s `mReverseComparator` **is fed only to the `Comparator()` question**. So changing either of these two places is not red. Changing "what is newly made is an AscendingSubMap" is what turns red.

### 6.17 The value-by-value comparison of CHashSet with Android's java.util.HashSet (this round)

**The sixteenth reference oracle (the same machine as the fourteenth and the fifteenth, reusing that base)** — `and15/java/util/`, on top of TreeMap / AbstractMap / AbstractSet / AbstractCollection, also added the four files with the package name changed, HashSet / HashMap / LinkedHashMap / LinkedHashSet. **Nine classes pass `javac` in one go** (HashMap's `TreeNode` grows on `LinkedHashMap.LinkedHashMapEntry`, so those two have to be brought in together; HashSet's `readObject` mentions `LinkedHashSet`, so this fourth one is brought along too). Directory `/home/xilong/hd8t/tmp/jprobe/and15/`, probe `HS36.java` → `hs36.txt`, **2686** lines of Q.

**How it was asked**: after four openings (an empty table, a capacity only, a capacity plus the load factor, loaded from another collection; including five load factors: the default 0.75, 0, a negative, NaN, a positive), a string of operations (add / addAll / remove / removeAll / retainAll / clear, including the null-element kinds and the empty-collection kinds). After every string it asks the text, the size, whether it is empty, the hash, one walk forward, one walk of toArray, equals of itself, and, for each of the eighteen values 0/1/2/3/4/5/9/16/17/-1/-2/1000000/21/37/64/128/30/40, contains, and containsAll of six collections; another family, "do one more operation" (`do:`), records what it hands back or the name it was refused with. **2686** lines landed in the cases (none dropped).

**Result: 2686 lines the same, one by one. No defect was caught.**

**The most interesting finding is the order — COMO's `HashMap` also implements treeifying**. Java's HashMap, when a single bucket holds 8 and the table is large enough (default TREEIFY_THRESHOLD=8, MIN_TREEIFY_CAPACITY=64), replaces that chain with a red-black tree, and from then on that bucket is ordered by hash; COMO's `libcore/src/como/util/HashMap.cpp` uses `TreeNode.h` and keeps `TREEIFY_THRESHOLD` and `MIN_TREEIFY_CAPACITY`. It really does follow Java. The probe uses the group 0/64/128/192/.../1280, "the same bucket" (all of them scatter into bucket 0), loaded together with the fill values to 26 elements (past the default move threshold of 24 → the table grows to 64 → bucket 0 holds 21 >= 8 → treeified). The reference values give `[448, 192, 0, 64, 128, 256, 320, 384, 512, 576, 640, 704, 768, 832, 896, 960, 1024, 1088, 1152, 1216, 1280, 1, 2, 3, 4, 5]` (448 and 192 moving to the front is the mark of that one treeifying) — COMO matches it to the character. **If this were not implemented, this one group alone would be all red; this batch therefore also checked, in passing, that Java HashMap's "a full bucket becomes a tree" semantics are kept on the COMO side.**

**Two differences that are "not at this layer" (recorded in the list at §8.10, not changed)**: (1) a non-trivial order such as `[-1, 0, -2, 1, 2]` is what Java produces when it scatters negative hashes into the same bucket (-1 / -2 / 0 all scatter into bucket 0). COMO answers the same stretch of order, character for character. (2) `newc:100,0.1;a:1,2,3` (initial capacity 100, load factor 0.1) answers `[1, 2, 3]` under both implementations — the bucket number depends only on `h & (n-1)` (`n` is 128 or 256 under the two implementations, but `1 & 127` and `1 & 255` are the same), and the order happens not to change. These are two of the five "same answer" lines of this batch.

**13 mutation groups, 10 red and 3 equivalent** (`/home/xilong/hd8t/tmp/mut36.py`): even when the one put in is already there, it says "changed"; taking away one that is not there also says "taken away"; asking whether this element is present is changed to asking whether this value is present; the batch given at the start does not check for "not there"; the size is answered as zero; it says it cleared and does not clear; the starting capacity of the default one is not Java's (the default 16 of `CHashMap::New` is changed to 4); the hash does not fold the high half into the low half; the load factor no longer checks "not a positive number"; a negative starting capacity is not refused either. **All three equivalent mutation groups are recorded**: the capacity formula of the backing table at the start, `Math::Max((size/.75)+1, 16)`, is rewritten as `Math::Max(size, 16)` — after `TableSizeFor` rounds both formulas up to a power of 2, they answer the same for every common size (a table for 17 converges to 32 either way). They are truly equivalent; `TableSizeFor` expanding one bit less (the sentence `n |= n>>16`) affects only capacity >= 65536, and this table never built one that large; changing `if (n < MIN_TREEIFY_CAPACITY)` to `if (n < MIN_TREEIFY_CAPACITY / 4)` lowers the treeifying threshold — but the only family in this batch that "fills the same bucket up to 21", after one resize, has a table size of 32 < MIN(=64), so both sides take resize and not treeifying, and the behavior agrees. **None of the three is the cases not being written enough. What is written there shows only once a larger scale is added.**
### 6.18 The value-by-value comparison of CHashMap with Android's java.util.HashMap (this round)

**The fifteenth reference oracle (the same machine as the fourteenth, the fifteenth, and the sixteenth, reusing that base)** — `and15/java/util/`, on top of HashMap / HashSet / LinkedHashMap / LinkedHashSet / TreeMap / AbstractMap / AbstractSet / AbstractCollection, is the same set. **Not a single character has to be changed** (the four that batch 36 brought in for HashSet are exactly the ones this machine uses). Directory `/home/xilong/hd8t/tmp/jprobe/and15/`, probe `HM37.java` → `hm37.txt`, **3640** lines of Q.

**How it was asked**: after four openings (an empty table, a capacity only, a capacity plus the load factor, loaded from another table; five load factors cover the default 0.75, 0, a negative, NaN, and a positive), a string of operations (put / putIfAbsent / remove / putAll / removeAll and retainAll on the values view / clear, including the null-key kinds, the null-value kinds, and the empty-collection kinds). After every string it asks the text, the size, whether it is empty, the hash, one walk of entrySet, one walk of keySet, one walk of values, the text of each of the three views, equals of itself, and, for each of the seventeen keys 0/1/2/3/4/5/9/16/17/-1/-2/1000000/21/37/64/128/30, containsKey and get, containsValue for each of ten values, and containsAll of five collections; another family, "do one more operation" (`do:`), records the old value it hands back or the name it was refused with. **3640** lines landed in the cases (none dropped).

**Result: 3640 lines the same, one by one. No defect was caught.** testHashMap 60 → 61 cases.

**The reference value that matters most: the bucket number.** `HashMap::Hash` is `h ^ (static_cast<UInteger>(h) >> 16)` (Java's `h ^ (h >>> 16)`). `Object::GetHashCode` answers, for a boxed Integer, the number it holds, so the bucket number is `(value ^ value>>>16) & (table length - 1)`. In the reference values, the group 0/64/128/…/1280, "the same bucket" (all of them scatter into bucket 0), loaded together with the fill values to 26 elements, stretches the table to 64, and bucket 0 holds 21 >= 8 → Java turns that chain into a tree. The answer is `[448=548, 192=292, 0=100, 64=164, …]` (448 and 192 moving to the front is the mark of that one treeifying) — COMO matches it to the character. **This one place was mutated on its own (`return h ^ (h>>>16)` changed to `return h`) and confirmed to turn red**, so it is not "happened to match". It is pinned by the reference values: take away the folding of the high half, and every line among the 3640 that involves order or a bucket number goes red.

**One pitfall of the probe itself (one round run for nothing)**: what a spec separates with `;` is "different operations", and each operation has to have its own prefix (`a:` / `rm:` / `pia:` / `ar:` …). My first version wrote `cal:` (that is a **question**, not an operation) into the spec, so the build threw RuntimeException and dyed red 120 lines of two whole specs; another place, `new;a:1=10;a:rm:1`, has a second `a:` that is extra, and has to be written `new;a:1=10;rm:1`. **The symptom is "a whole batch of specs all answer !RuntimeException", and one look shows the encoding was written wrong, not the implementation.**

**Two signature pitfalls on the COMO side (neither compiles)**: (1) the second parameter of `IMap::Get` is `[out] IInterface&& value`, what comes out is `AutoPtr<IInterface>&`, and an **lvalue** has to be handed over, `m->Get(k, v)`. Writing `&v` (that is `AutoPtr<IInterface>*`) does not compile — while `Remove`'s is `[out] IInterface** prevValue`, and that one does want `&pv`. (2) `ICollection::Probe(some AutoPtr<ICollection>)` picks the wrong overload. Passing the raw pointer that `.Get()` produces is the steadier way.

**15 mutation groups, 12 turned red and 3 whose anchors were written wrong** (`/home/xilong/hd8t/tmp/mut37.py`): the hash does not fold the high half, Get answers empty, ContainsKey always answers false, Put does not really put, Remove does not really delete, Clear is empty talk, ContainsValue always answers false, PutIfAbsent goes the way of Put, the constructor does not check that the load factor is not a positive number, the constructor does not check that the initial capacity is negative, PutAll really does not call PutMapEntries, TableSizeFor expands one bit less. **The three (GetKeySet / GetValues / GetEntrySet each hand back the wrong view) had their anchors written wrong and were not applied.** These are places this batch did not get to check. **One pitfall of the script itself**: the first version's `subprocess.run(...).text` has no such attribute on Python 3.7. The first run crashed on the spot at the first group, and **without restoring left `HashMap::Hash` in the mutated state**, so the second version reported it NOT APPLIED (it had in fact already been mutated) — fortunately, the FAILED from running the tests with the mutation that time became the evidence that it turned red. **A mutation script has to guarantee that every path restores.**

**Braces of single-line ifs, in two places (the same style)**: in the generators of three batches, the 35th (treemap, 54 places), the 36th (hashset, 32 places), and the 34th (treeset, 25 places), every `if (cond) action;` was changed to `if (cond) { action; }` (commits 4de350c2 and bc9f5c49; the script `/home/xilong/hd8t/tmp/brace_if.py` handles it line by line and keeps the original line breaks).
### 6.20 The five newly added ones that "read as unsigned": 49 lines, the same as Java one by one (2026-10-24)

Reference oracle `/home/xilong/hd8t/tmp/jprobe/U67.java` → `u67.txt`. 28 lines ask `Integer`, 21 lines ask `Long`: five combinations of `compareUnsigned` (including `(-1, 1)` and `(MIN, MAX)`, which are exactly where "read as unsigned" and "read as signed" go opposite ways), `divideUnsigned`/`remainderUnsigned` (including `(-1, 2)`, `(MIN, 2)`, and a divisor of 0), `parseUnsignedInt`/`parseUnsignedLong` (`4294967295` → -1, `18446744073709551615` → -1, a leading `+`, a leading `-`, one digit past the bound, `0x10`, an empty string, the two radix bounds, and a leading space `" "`).

**49 lines the same, one by one. Nothing that answered wrong was caught** (the implementation was newly written this round). Two conversions of the kind "Java has it and this library does not": when the divisor is 0, Java throws `ArithmeticException`, and this library answers `E_ILLEGAL_ARGUMENT_EXCEPTION` (written `!IllegalArgumentException` in the reference table); the rest of the refusals are all `E_NUMBER_FORMAT_EXCEPTION`.

5 mutation groups, all red (`/home/xilong/hd8t/tmp/mut69.py`): `CompareUnsigned` compares as signed, `DivideUnsigned` divides as signed, a divisor of 0 is not refused, `ParseUnsignedLong`'s upper bound is taken as `0x7FFF…` (so `18446744073709551615` is refused), and **the code for a divisor of 0 is changed back to `E_ILLEGAL_ARGUMENT_EXCEPTION`**.

**One correction of my own (worth remembering)**: the first version answered "divisor 0" as `E_ILLEGAL_ARGUMENT_EXCEPTION`, on the ground that "this library has no code corresponding to Java's ArithmeticException" — **it was never looked up at all**. This library has `E_ARITHMETIC_EXCEPTION` (`core/Exceptions.cdl:29`). `BigDecimal::Divide`, `BigInteger`, and `CMath::FloorDiv` all use it. After changing to that, the wording in the cases, "if it is not NumberFormat, write !ArithmeticException", was tightened to "write the name per code, and write the ECode numeric value for anything else". Otherwise answering wrong as IAE would still be green — the mutation group added for that is exactly "change it back to IAE", and it goes red now. **The clue "our own side is inconsistent" was missed by me this time: before adding a new API, grep the codes the same family already has.**

### 6.21 Integer.getInteger / Long.getLong: 23 lines, the same as Java one by one (2026-10-24)

Reference oracle `/home/xilong/hd8t/tmp/jprobe/G67.java` → `g67.txt`. The probe first puts twelve names into the property table, then asks: `42`, `0x10`, `010`, `#11`, `+7`, `-7`, `abc`, `" 42"` (a leading space), an empty string, `4294967296` (past Integer), `0xFFFFFFFFFFFFFFFF` (past Long), a name that is not in the table, a null name, and four forms that carry a default.

**23 lines the same, one by one.** A few Java facts, written down: `getInteger` reads through `Integer.decode` (so `"0x10"` is 16, `"010"` is 8, and `"#11"` is 17), **a leading space is not recognized** (`" 42"` is "none"), **one past the bound is also "none"** (`"0xFFFFFFFFFFFFFFFF"` given to Long overflows decode, so null), **a null name is not reported as an error** (Java swallows the NPE along with it, and the answer is still null); the form with a default uses the default only when "nothing was read".

4 mutation groups, all red (`/home/xilong/hd8t/tmp/mut70.py`): does not call `Decode` (so whatever is asked is "none"), the one with a default does not give the default, a null name reports an error, and Long's default is not given.

**One pitfall in the process (this time it was really stepped on; written down)**: when the mutation script ran, it restored "the backup that already existed from the previous round", **overwrote the code I had just fixed by hand**, and what I committed afterwards was the overwritten version — so the previous commit says "core: a divisor of 0 returns E_ARITHMETIC_EXCEPTION — the previous commit picked the wrong code", and that half did not actually go in (`git show 16b77ffc:libcore/src/como/core/CInteger.cpp` shows it is still the old version). This round's commit (bf155fae) fills it in. Two rules: **the mutation script's backup directory is created fresh each time** (the previous round's is not reused), and **before committing, check the key lines with `git show HEAD:file` / `git diff`**.

### 6.22 CClass: assignable, cast, kind, and the interfaces handed over (2026-10-25, four new cases)

`testClass` 7 → 11 cases. The original 7 cases only ask "how it is constructed, and whether the name and the metadata are right". They never asked `IsAssignableFrom` / `Cast` / `IsInterface` / `GetInterfaces`:

| Case | What is asked |
|---|---|
| `TestWhatIsAssignableFromWhat` | reflexive (a coclass and an interface each answer true of themselves), `IInteger` answers true of `CInteger`, `CInteger` answers false of `IInteger`, and both `IInteger` and `CInteger` answer false of `ILong` |
| `TestCastAnswersWhatBelongsAndRefusesWhatDoesNot` | a cast hands over **the same pointer** (not a copy); a text used on an integer's `Cast` is refused and hands nothing over |
| `TestWhatAKindOfClassIs` | a coclass and an interface each answer `IsInterface` (one false, one true), and both answer false for `IsArray`/`IsPrimitive` |
| `TestTheInterfacesOfAClassAreAllInterfaces` | every interface `CInteger` hands over calls itself an interface, and `IInteger` is among them |

**No defect was caught** (all four green). The check rests on mutation (`/home/xilong/hd8t/tmp/mut79.py`, three groups, all red): `Class::IsAssignableFrom` always answers true → the first one goes red; the coclass branch of `Cast` no longer asks `IsInstance` → the second one goes red; `IsInterface` always answers false → the third and fourth go red.

About the reference values: the "reference values" of this batch are not the JDK — `IClass` describes COMO's own coclass/interface, and what can be compared is only the algebra written into the contract (reflexivity, the direction of the subtype, a cast handing over the same object, an interface being an interface), so there is no value-by-value comparison table.

### 6.23 The second batch of CClass: built-in types, arrays, wrapper classes, lookup by name (four more, and the place in §5.35 was caught)

`testClass` 11 → 15 cases:

| Case | What is asked |
|---|---|
| `TestABuiltInTypeIsReachedByName` | `GetPrimitiveClass("Integer")`: `IsPrimitive` true, `IsArray`/`IsInterface` false, `GetKind` is `PRIMITIVE`; the name is **case-insensitive** ("integer" looks up the same class); a name that is not a built-in type is refused |
| `TestAnArrayTypeKnowsItsElement` | `GetArrayClass(element)`: `IsArray` true, `IsPrimitive` false, `GetComponentType` is that element, and the element of an array of arrays is that array; **`GetComponentType` of a built-in type answers NOERROR + null** (Java is also null, not an exception — my first version wrote "it should be refused", and the expectation was wrong) |
| `TestAWrapperAnswersTheTypeItWraps` | `class(CInteger)->GetWrapperClass()` is `GetPrimitiveClass("Integer")`; a class object that is not a wrapper class (`IInteger`'s) is refused |
| `TestANameIsWhatAnswersAndWhatIsLookedUp` | `GetCanonicalName` is the fully qualified name, `ForName(it)` looks up the same class, and an unrecognized name is refused — this one caught §5.35 |

4 mutation groups (`mut80.py`): `GetCanonicalName` changed back to `name = mName` → red; `GetComponentType` answers itself → red; the `CInteger` branch of `GetWrapperClass` is rewritten → red; **removing the sentence "if it is not a coclass, refuse" → green**, an equivalent mutation (the name chain does not match `IInteger` to begin with, and it lands on the same refusal).

**Three more in the third batch (15 → 18 cases)**:

| Case | What is asked |
|---|---|
| `TestAnInterfaceKnowsItsObjects` | an interface's class object answers true that an object implementing it is an instance; answers false of a text; **answers false of `nullptr`** |
| `TestAsSubclassAnswersWhatIsOneAndRefusesWhatIsNot` | `CInteger`'s class `AsSubclass(IInteger's class)` answers itself (the same class object); the other way round is refused (`E_CLASS_CAST_EXCEPTION`) |
| `TestTheModifiersOfAKindOfClass` | a coclass has the `PUBLIC` bit on and the `INTERFACE`/`ABSTRACT` bits off; an interface has all three bits on |

**Two Java facts (my first version wrote them wrong, and the implementation corrected them; written down so they are not repeated)**:
1. **`Class.isInstance(null)` answers `false`** — only a **cast** lets null through (`Cast(null)` answers NOERROR). Asking "is it an instance" of null answers false. My first version wrote "null is an instance of every type". Wrong.
2. **The direction of `asSubclass`**: Java's signature is `this.asSubclass(supertype)`. It requires that **the class being called is a subtype of the parameter class**, and it answers itself back. So `CInteger's class .asSubclass(IInteger's class)` succeeds, and the other way round is `ClassCastException`. My first version wrote the direction backwards.

3 mutation groups, all red (`mut80.py`): `AsSubclass` no longer asks assignable-from, `IsInstance` always answers true, and a coclass's `GetModifiers` answers 0. **The `GetModifiers` group was not caught by the first version** — my assertion only checked "the `INTERFACE`/`ABSTRACT` bits are 0", and 0 satisfies that too; after adding "the `PUBLIC` bit must be on" it goes red (the old fault of "the case asserts only one side", again).

### 6.24 CArrayDeque compared line by line with the JDK's java.util.ArrayDeque (2026-10-26, 77 lines)

`testArrayDeque` 13 → 15 cases. The reference oracle is the JDK 17 on this machine, `java.util.ArrayDeque` (this class has no Android change, and following the old rule since batch 41 it is taken directly as the reference values): probe `/home/xilong/hd8t/tmp/jprobe/ADQ66.java` → `adq66.txt`, **all 77 lines entered the table**. Each line is a string of steps, and each step has one answer:

```
n / nr:K / nc:1,2      three ways to construct (no argument, with a room, constructed from a collection)
af al a of ol o pu     six entry points (AddFirst/AddLast/Add/OfferFirst/OfferLast/Offer/Push)
gf gl pf pl pe el      GetFirst/GetLast/PeekFirst/PeekLast/Peek/Element
rf rl rm pop           RemoveFirst/RemoveLast/Remove/Pop
pof pol po             PollFirst/PollLast/Poll
rfo rlo rb             RemoveFirstOccurrence/RemoveLastOccurrence/Remove(obj)
sz ie ct cl ta str     Size/IsEmpty/Contains/Clear/ToArray/ToString
aa / aas               AddAll(collection) / AddAll(itself)
ifk idk in ih ir       walks in the two directions, and Next/HasNext/Remove
```

**75 lines the same, one by one. Only the two lines "an empty deque adds itself" differ** (§5.36). After the change, 77/77.

A few Java facts fixed while writing the table (used again when writing tests of the same kind):

- **Putting "none" in is NPE throughout** (nine places: af/al/a/of/ol/o/pu/aa), while **`contains(null)`/`remove(null)`/`removeFirstOccurrence(null)` answer false** (they only compare, and do not compare against empty) — the same line as LinkedBlockingDeque in batch 44;
- **Hitting "none" while constructing from a collection is NPE, and the ones already put in stay** (`aa:1,~` → size 1 after the NPE);
- When empty, `getFirst/getLast/element/removeFirst/removeLast/remove/pop` answer `NoSuchElementException`, while `peek*/poll*` answer "none";
- **An element that is itself is written `(this Collection)` inside `toString`** (the `ad:d` line: `[1, 2, (this Collection)]`), and what `toArray` hands over is that object itself;
- On a walk, `remove()` answers `IllegalStateException` when `next()` has not been called, and deleting the same position twice does too;
- **Both a negative and 0 of `nr:` can be constructed** (the capacity is only a hint; Java's `ArrayDeque(int)` also starts from 8);
- After one trip around the ring (twenty in first, then eight more, then three taken from the front, then two more in at the front) the order is as before — what this pins is the mask of `SlotOf` and head returning to zero.

**What a walk does after it has been changed did not enter the table**: the walk of JDK 17's `ArrayDeque` does not always throw `ConcurrentModificationException` when "the queue has been changed after the walk was made" (measured: `it.next(); d.add(4); it.next()` answers the next one as usual), which differs from this side's "always answer CME". This is an existing design difference (the existing `TestAWalkIsRefusedOnceTheDequeIsChanged` locks this side's contract). This batch does not change it, and it does not enter the reference table. It is recorded here for later lookup.

### 6.25 CBase64 compared line by line with the JDK's java.util.Base64 (2026-10-26, 127 lines)

`testBase64` 16 → 17 cases. The reference oracle is the JDK 17 on this machine, `java.util.Base64` (harmony-tests has no class of this kind. This batch's comparison is not hung on "migration"; it only borrows the machine): probe `/home/xilong/hd8t/tmp/jprobe/B64_67.java` → `b64_67.txt`, **all 127 lines entered the table**. Each line is one complete run, and the answer is hex bytes throughout (the encoder's output and the decoder's input are both written this way, so newlines and spaces do not get mixed into the table):

```
e / eu / en / em / emN / emb   basic / URL / no padding / MIME / MIME line length N / a separator that contains letters (refused)
es                             encodeToString
et:HEX,SIZE                    encode into an array of a given size, and answer how many were used
d / ds / du / dm               basic / basic (string) / URL / MIME decode
dt:TEXT,SIZE                   decode into an array of a given size, and answer how many were used
```

Inside `HEX`, `41*100` is one byte repeated. Inside `TEXT`, `\r`, `\n`, and `%20` each stand for themselves.

**127 lines the same, one by one. No defect was caught.** Java facts that were pinned (used again when writing tests of the same kind):

- `encode(new byte[0])` is **an empty array**, not `==` (the `e:` lines);
- **The decoder allows a missing padding at the end**: `AA`→1 byte, `AAA`→2, `AB`→1 (the last four bits are dropped, so it is `00`), `ABC`→2; while `AAAAA` (1 left after groups of 4) is refused;
- **Anything after padding is refused throughout** (both basic and MIME: `AA==AA==`, `AA=A`, `A===`, `====` are all IAE), but MIME **allows, after padding, only characters it ignores** (`AA==` followed by a space → `00`);
- **The MIME decoder ignores everything outside the alphabet**: `!!!!` → empty, `AA!!==` → `00`, a single space → empty; the basic decoder ignores none of them (a space in any position is IAE);
- The two alphabets do not accept each other: the basic decoder refuses `-_8=`, and the URL decoder refuses `+/8=`;
- `getMimeEncoder(lineLength, sep)`: **lineLength is first rounded down to a multiple of 4** (6 → 4, so `em6` breaks a line every 4 characters); **when lineLength is not greater than 0 it falls back to the RFC4648 basic encoder** (both 0 and 2 answer the basic output with no line break); a separator that contains an alphabet character → IAE;
- Encoding/decoding into an array the caller gave: it does not fit → IAE (`et:00,3`, `dt:AA==,0`); it fits → the count used is answered (`et:41*100,140` → 136, `et:,1` → 0).

**Twelve mutation groups. Eleven turned red at once, and the one left turned red after five specs were added** (`/home/xilong/hd8t/tmp/mut_b64.py`): line length is not rounded down (this group's behavior is **it sticks**, rc=124), the last stretch never gets padding, MIME no longer ignores characters outside the alphabet, MIME no longer allows stray characters after padding, missing padding is refused outright, the basic decoder is changed to the URL table, the URL decoder is changed to the basic table, the encoder always uses the basic alphabet, no room is left for the newline (rc=134), and encoding/decoding into an array that does not fit is not refused (rc=134).

The group that was green is "write one extra newline after the last stretch that is a whole line": the first version of the reference table **had no input whose "last stretch is exactly a whole line, and there is exactly no remainder after it"** (`em:41*57` and `em:41*114` are whole lines of 76 characters, and `em4:41*3` and `em4:41*6` are whole lines of 4 characters). After those were added, it turned red. **This is another confirmation of the line from batches 59, 60, and 61: "when a mutation does not turn red, first consider whether this family was asked."**

One pitfall on the test side: `String out;` is **an empty reference**. `out.string()` answers `NULL`, not an empty string, so the accumulator always starts from `String out("")` (8 lines of the first version, "the answer is empty", were all red, for exactly this reason).

### 6.26 CObjects compared line by line with the JDK's java.util.Objects (2026-10-26, 82 lines)

A new `test/libcore/como/util/objects` (`testObjects`, 2 cases). The reference oracle is the JDK 17 on this machine, `java.util.Objects`: probe `/home/xilong/hd8t/tmp/jprobe/Obj68.java` → `obj68.txt`, **all 82 lines entered the table**.

The surface asked (one line, one question, one answer):

```
eq:a,b          equals (none/none, one none, the same value in different boxes, across types)
dq:a,b          deepEquals (arrays, nested arrays, different lengths, an array and something that is not an array)
hc / h / h1 / h2  hashCode, hash(), hash(a), hash(a, b) (including "none")
ts / tsd        toString, toString(o, default)
cmp / cmn       compare (the natural-order comparator / the comparator is empty)
rn / rnm        requireNonNull (two forms)
isn / nn        isNull / nonNull
ci / cft / cfs  checkIndex, checkFromToIndex, checkFromIndexSize (including the extremes at both ends of Integer)
```

Arrays are written `A(v,v,...)`, and may be nested. On the COMO side, `CoreUtils::Box(Array<IInterface*>)` builds a `CArray` — **an empty array has to be `CArray::New` by itself**, because `CoreUtils::Box` answers nullptr for an empty array (it has to ask the array's interface from the first element). The first version had no such branch, so `dq:A(),A(1)` became "two null pointers", and that mutation group was therefore falsely green.

**81 lines the same, one by one. Only the line `cfs:1,0,-2147483648` differs** (§5.37). After the change, 82/82.

Java facts that were pinned (used again when writing tests of the same kind):

- `hash()` is the hash of an empty array, and answers **1**; `hash((Object) null)` is 31; `hash(1, null)` is 992;
- `hashCode(null)` answers 0, and `hashCode(Integer)` is the number it holds;
- `toString(null)` answers `"null"`, and `toString(null, d)` answers d;
- `deepEquals` compares **arrays of the same length** element by element, and may nest; different lengths answer false; an array and something that is not an array answer false; (COMO has only one kind of array, and Java's layer of "primitive array vs boxed array" has no counterpart. Measured: JDK 17's `deepEquals(new int[]{1}, new int[]{1})` also answers true — it itself compares by element)
- `checkIndex(index, length)`: when `0 == length`, any index is refused (`ci:0,0`);
- `checkFromToIndex` allows `from == to` (an empty window), and `to == length` counts as inside too;
- `checkFromIndexSize`'s `size` may be 0, but `from == length` and `from > length` differ: the former is accepted, the latter is refused; among the combinations where all three are `Integer.MAX_VALUE`, a `size` of `MAX` with `from` not 0 is refused throughout.

**One recorded, and not entered in the table**: `Objects.hashCode("abc")` is not the same number on the two sides — Java is 96354 (base 31), and this side's `String` hash is BKDR (the family difference already recorded in §8), so the table asks only integers.

### 6.27 CStringJoiner compared line by line with the JDK's java.util.StringJoiner (2026-10-26, 52 lines)

`testStringJoiner` 4 → 5 cases. The reference oracle is the JDK 17 on this machine, `java.util.StringJoiner`: probe `/home/xilong/hd8t/tmp/jprobe/SJ69.java` → `sj69.txt`, **all 52 lines entered the table**.

The surface asked: two constructors (delimiter only / delimiter + prefix + suffix), `add` (including "none" and empty text), `setEmptyValue` (including setting it again, and setting it to an empty string), `toString`, `length`, `merge` (empty against empty, ones with a prefix and a suffix, merging itself, merging twice in a row, the one being merged is empty, **what is merged in is the whole stretch someone else has already joined**).

**52 lines the same, one by one. No defect was caught.** Java facts that were pinned (used again when writing tests of the same kind):

- The `length` of an empty joiner is `prefix.length() + suffix.length()`, and `toString` is `prefix + suffix`; after `emptyValue` is set, both follow it; once `add` has been called, `emptyValue` never counts again;
- `add(null)` writes the four characters `null`, and `add("")` writes nothing (`length` is still 0);
- **`merge` takes the whole stretch of content someone else has already joined** (with its prefix removed), so `["1","2"]` merged in is one element `1,2` and not two: after `a:9`, merging `1,2` gives `9,1,2` (length 5), not the three elements of `9,1,2`;
- Merging an empty joiner (`value == null`) does nothing, even if it has set `emptyValue`;
- **Merging itself** appends the content once more: `1,2` → `1,2,1,2` (one with a prefix and a suffix is `[1,1]`);
- A constructor argument that is "none", in any of the three forms, is NPE throughout, and `setEmptyValue(null)` is NPE too.

Twelve mutation groups, all turned red (`/home/xilong/hd8t/tmp/mut_sj.py`): `length` forgot to add the suffix, answers 0 when empty, an empty value carries no suffix, a merge also brings along the other one's prefix, merging an empty one still appends, `add` does nothing, `emptyValue` is never used, when empty it answers only the prefix, writing carries no suffix, one extra delimiter before the first element, an empty delimiter is still called (segmentation fault), and an empty suffix is still called (segmentation fault).

**One pitfall of the script (the same family as batches 37 and 41)**: the field separator of the reference-value file cannot be `|` — in this batch's specs `|` is the separator of "the three stretches of the shape" (`n3:,|[|]`), so `Q|spec|answers` breaks at the first `|` as soon as it is parsed, the spec is cut down to `n3:,`, and the run is a segmentation fault. Changed to `#` as the outer separator, and the inside of an answer still uses `|`. Each looks after its own end.

### 6.28 The list `Arrays.asList` hands over, compared line by line with the JDK (2026-10-26, 20 lines)

`testArrays` 43 → 44 cases. The reference oracle is the JDK 17 on this machine, `java.util.Arrays.asList` (harmony-tests has no class of this kind): probe `/home/xilong/hd8t/tmp/jprobe/ASL70.java` → `asl70.txt`, **all 20 lines entered the table**. Each line is a string of steps. Each side keeps that `Integer[]` and the list on top of it, and one column of the answer is **the array itself** (to see whether a change of the list wrote through).

```
a:1,2,3        construct the array and the list (a is an empty array)      arr  what the array holds now
gt / st        Get / Set (Set answers the old value)          sz / ie  size / whether empty
add / adi      Add(e) / Add(index, e)           rm / rmi  Remove(obj) / Remove(index)
cl             Clear                            ct / io   Contains / IndexOf
ta / str       ToArray / ToString               lk in ih ir  the walk, Next, HasNext, Remove
sub:f,t        SubList                          sset:i,v      Set through the window
```

**5 lines red before the change, 20/20 after** (the five places in §5.38). Java facts that were pinned:

- `get`/`set` past either end of the array both answer ArrayIndexOutOfBoundsException, and `set` writes through onto the array (`arr` changes with it);
- `add`/`add(index)`/`remove(obj)`/`remove(index)`/`clear` are UOE throughout;
- **`iterator().remove()` is UOE whether it has walked or not** (what Java gives this list is its own `ArrayItr`), while an ordinary `AbstractList.Itr` is IllegalStateException before it has walked — the two codes differ, and they are two things;
- `contains(null)` / `indexOf(null)` answer false / -1 (not NPE);
- `set` of `subList(1,3)` writes through onto the array, `subList(2,1)` answers IllegalArgumentException, and a window out of bounds answers IndexOutOfBoundsException;
- `toString` is `[1, 2, 3]`, and `toArray` is a copy (changing it does not move the array).

**All five places this batch caught are of the family "drop the answer of the one underneath"** (`AddAll` of batch 34, and the walks of batches 45 and 49, are the same family). Worth writing down as the clue for the next batch: wherever there is `x->Y(); return NOERROR;`, ask what to do when Y refuses.

### 6.29 The read-only list (Collections.unmodifiableList), compared line by line with the JDK (2026-10-26, 27 lines)

`testCollections` 11 → 12 cases. The reference oracle is the JDK 17 on this machine, `Collections.unmodifiableList`: probe `/home/xilong/hd8t/tmp/jprobe/UC71.java` → `uc71.txt`, **all 27 lines entered the table** (20 lines constructed with `ArrayList`, 7 lines constructed with `LinkedList` — only the latter reaches `UnmodifiableList`; the former reaches `UnmodifiableRandomAccessList`).

```
a:1,2,3 / b:1,2,3   the list constructed from ArrayList / LinkedList, and the read-only view on top of it (a and b are empty)
arr                 what the list underneath holds now (to see whether anything wrote through)
gt st sz ie cl      Get / Set / size / whether empty / Clear
add adi rm rmi      Add(e) / Add(i,e) / Remove(obj) / Remove(i)
ct io ta str        Contains / IndexOf / ToArray / ToString
lk in ih ir         the walk, Next, HasNext, Remove
li lin lir lis lia  the list walk, Next, Remove, Set, Add
sub:f,t             a window on the read-only view          ssz sget sst sadd srm ssub  that window itself
```

**5 lines red before the change (two of them segmentation faults), 27/27 after** (the two places in §5.39). Java facts that were pinned:

- `get`/`contains`/`indexOf`/`toArray`/`toString`/`size` of the read-only view answer as usual, and out of bounds answers IndexOutOfBoundsException;
- `set`/`add`/`add(i)`/`remove(obj)`/`remove(i)`/`clear` are UOE throughout, and the list underneath does not change a single element (the `arr` column keeps that);
- `remove` of both walks is UOE (`iterator().remove()` is UOE even when next has not been called, the same family as the fixed-length list), and `listIterator().set()/add()` is UOE too;
- The window: the size of `subList(1,3)` is 2, and `toString` is `[1, 2, 3]` of **the whole list** (the toString of Java's `unmodifiableList.subList()` goes through the list underneath). The window's `set`/`add`/`remove` are UOE too, and a window can be opened on the window again;
- `subList(2,1)` answers IAE, `subList(-1,2)` and `subList(0,9)` answer IOOBE, `subList(0,0)` is an empty window, and `subList(0,3)` is the whole list; asking that window again after it was refused (the table asks `ssz` next) Java answers NPE.

**The lesson of this batch is the same family as the previous one**: `x->Y(); ...; return NOERROR;` and "using `VALIDATE_NOT_NULL` on an out-parameter reference" both swallow a refusal. The symptom of the former is "it answered done, and handed out an empty one", and the symptom of the latter is "this entry has never been usable".

### 6.30 CStringTokenizer compared line by line with the JDK's java.util.StringTokenizer (2026-10-26, 24 lines)

`testStringTokenizer` 12 → 13 cases. The reference oracle is the JDK 17 on this machine, `java.util.StringTokenizer` (this class also has no Android change): probe `/home/xilong/hd8t/tmp/jprobe/ST72.java` → `st72.txt`, **all 24 lines entered the table**.

```
c:text@marks      one walk (@ splits the two stretches, ~ is "none")      cr:text@marks  hand the marks over as parts too
nt                 NextToken                             ntd:marks      change to another set of marks and take again
ne                 NextElement                           hm  hn         whether there is a next one
ct                 CountTokens (does not move the walk)
```

**The same, one by one. No defect was caught** (the second round added two lines before one mutation group was pinned; see below). Java facts that were pinned:

- **The marks are "a set of characters", not "a stretch of text"**: where the break falls has nothing to do with the order the marks appear in the text;
- Marks at the start and at the end do not count as parts (`" a  b "` has only the two parts a and b), and consecutive marks do not produce an empty part either;
- **`returnDelims` hands every mark over as one part too** (`"a,,b"` is the four stretches a, `,`, `,`, b), and a text that is all marks still hands those marks over when this bit is on, and is 0 stretches when this bit is off;
- **The marks `nextToken(marks)` replaces are permanent** (the next question goes on using the new set), and if `hasMoreTokens` was asked before the change, the position it computed has to be thrown away and recomputed — this line shows only when "the previous question is `hm`": the line `c:,a@ ;hm;ntd:,;nt;nt` among the 24 was added for it (without this line, the `mDelimsChanged` mutation group is green);
- **`countTokens` does not move the walk** (asked three times in a row, it answers 2 each time), and it counts only **what is left** (after one is taken away, what it answers is the count left);
- After the walk is finished, `nextToken`/`nextElement` answer `NoSuchElementException`, and `hasMoreTokens`/`hasMoreElements` answer false and do not throw;
- **An empty text is 0 stretches**; **an empty mark set equals "no marks"** (`"abc"` with empty marks is 1 stretch, `abc`);
- `nextElement` and `nextToken` walk the same position (one question after the other is two parts).

Seven mutation groups, all turned red (`/home/xilong/hd8t/tmp/mut_st.py`): skip a mark that ought to be handed over, a mark is at hand and is not handed over, the marks that were replaced are thrown away at once, counting starts from the beginning, always answer "there is a next one", parts are counted from the beginning, and the widest mark is counted as the narrowest. The symptom of the group "a mark is at hand and is not handed over" is **it does not finish** (the loop of `countTokens` spins in place, rc=124). A single run has to be given a timeout before it can be reported.

**One difference recorded and not changed** (§8, item 11): `new StringTokenizer(text, null)` answers NPE on both sides, but **the answer is on different calls** — Java accepts it in the constructor (`delimiters = null` is "no marks"), and the NPE comes only at the first `hasMoreTokens`/`nextToken`, inside `skipDelimiters`; this side's constructor refuses. What the two sides construct is unusable either way. The difference is only "when it refuses", so it was not changed, and it did not enter the table (the line that did enter the table can only show this difference of timing).

### 6.31 CObservable compared line by line with the JDK's java.util.Observable (2026-10-26, 15 lines)

`testObservable` 2 → 3 cases. The reference oracle is the JDK 17 on this machine, `java.util.Observable` (deprecated, but the behavior is fixed): probe `/home/xilong/hd8t/tmp/jprobe/OB73.java` → `ob73.txt`, **all 15 lines entered the table**. What this table asks is not the return value. It is **what the observers were told, and in what order they were told** (that column of the answer is written `3:~,2:~,1:~`), so each side writes an observer that records names by number, records every `update` into a shared log, and the `lg` step takes the log away and clears it.

```
o:1,2 / do:1 / dos   add / delete one by one / delete all (the number is the observer's name, and once made it is used from then on)
sc / cc / hc         SetChanged / ClearChanged / HasChanged
no / noa:7           notify (no argument / with 7, ~ is "none")
co / lg              how many / take the notification log away
selfdel:1            that observer deletes itself the next time it is told
addnew:1,3           that observer adds 3 the next time it is told
```

**The same, one by one. No defect was caught.** Java facts that were pinned:

- **The order of telling is the reverse of the order of registering** (when `o:1,2,3` is told, it is 3, 2, 1) — this is Java's `Observable` walking backwards on purpose;
- Without `setChanged()` nothing is told, **and `hasChanged` is cleared before the telling** (so asking after the telling is finished is false, and coming again in the middle of the telling tells nothing either);
- Adding the same observer twice counts as one; deleting one that was never added changes nothing; after deleting all, it is 0;
- **An observer deleting itself while it is being told is allowed** (Java copies the array first and then walks). This round it still receives, and the next round it is gone;
- **An observer added while being told does not receive this round** (same as above; the copy does not have it), and it receives the next round;
- `notifyObservers()` and `notifyObservers(null)` are the same (the argument is "none");
- The order depends only on the order of registering: when `o:2,1` is told, it is 1, 2.

Eight mutation groups, all turned red (`/home/xilong/hd8t/tmp/mut_ob.py`): tell in the order of registering (rather than the reverse), do not clear `mChanged` after telling, tell without checking `mChanged`, the same observer can be added twice, deleting one becomes deleting all, deleting all becomes not deleting, `hasChanged` always answers false, and `countObservers` always answers 0.

**This batch has no implementation change**: `Observable.cpp` was already written to follow Java (even the line "copy one first, then walk it backwards, and clear `mChanged` as soon as the copy is done" is right), so only the table and the mutations were added.

### 6.32 `Collections::Sort` filled in (2026-10-26, 6 cases)

The whole tree originally **had no sorting at all**: neither `Collections` nor `Arrays` had `Sort` (`grep Sort libcore/inc/como/util/*.h` is empty), and a place that needs to sort by size can only write it itself. This batch fills in the counterparts of Java's `Collections.sort(list)` and `Collections.sort(list, cmp)`:

```cpp
static ECode Sort(IList* list, IComparator* comparator);
```

When `comparator` is empty, the element's own order is used (`IComparable::Probe`; if it cannot be got, the answer is `E_CLASS_CAST_EXCEPTION`). The method follows Java: first copy the list into an array, sort on the array, then write back into the list's positions one by one — so

- **A list that cannot be written (a read-only view, and one other than the fixed-length array view) is refused at the first write, and nothing has been changed**;
- The fixed-length view `Arrays.asList` hands over **can be written** (its `set` is allowed), so after the sort the array changes with it;
- An empty list and a list with one element are left alone (not even `get` is asked);
- **The order is stable**: when the comparator says two are the same, the original order is kept (merge sort; when the two sides are equal, the left half is taken first).

Every expected value of the check comes from the same batch of operations on the JDK 17 on this machine (probe `/home/xilong/hd8t/tmp/jprobe/SORT74.java`):

```
[3,1,2]                        -> 1,2,3
[5,3,5,1,3]                    -> 1,3,3,5,5
[21,11,22,12] compared by the tens digit         -> 11,12,21,22   (stable)
[21,11,22,12] reverse order             -> 22,21,12,11
[] / [7]                       -> - / 7
Arrays.asList(new Integer[]{3,1,2}) after the sort -> the array is [1, 2, 3]
Collections.unmodifiableList(...)  -> UnsupportedOperationException, contents unchanged
40 numbers (i*7)%41 laid down backwards          -> 1..40
```

**One "mutation that did not turn red" was checked out and is equivalent**: removing the sentence in the merge that "copies what is left on the right all at once" **cannot be seen** — each half has already been sorted onto `all` in the recursion, and the target positions of the ones left on the right, `from + |L| + k + j`, are exactly the positions they are sitting at now, `mid + k + j` (because `|L| = mid - from`), so that sentence idles. The sentence for what is left on the left is otherwise — remove it and it turns red at once. The other five mutation groups (on a tie while merging, take the right first; do not copy what is left on the right; do not write the last position back; an element with no order is let straight through; an empty list is sorted too) all turned red (`/home/xilong/hd8t/tmp/mut_sort.py`).

### 6.33 Two simple entries compared line by line with the JDK's AbstractMap.SimpleEntry / SimpleImmutableEntry (2026-10-26, 17 lines)

`testSimpleEntry` 8 → 9 cases (one table asks both classes together, because their contract is on `IMapEntry`). The reference oracle is the JDK 17 on this machine, `AbstractMap.SimpleEntry` and `SimpleImmutableEntry`: probe `/home/xilong/hd8t/tmp/jprobe/SE75.java` → `se75.txt`, **all 17 lines entered the table**.

```
n:k,v / ni:k,v   construct a mutable / immutable entry      ncopy  construct another from the entry that exists
gk gv            key / value                        str  hc  text / hash
sv:v             SetValue (answers the old value)             eq / eqi / eqn  compared with a mutable entry / with an immutable entry / with something that is not an entry
hm:k,v,..        one table                          es  en     the table's entry view and the next entry
get:k            what this key in the table is now
```

**The same, one by one. No defect was caught.** Java facts that were pinned:

- `equals` of both classes compares only the key and the value (mutable and immutable are equal **to each other**); compared with something that is not an entry, it is false; key and value both swapped (`n:1,2;eq:2,1`) is false;
- `hashCode` is `the key's hash ^ the value's hash` (`1,2` → 3, `~,~` → 0, `-1,0` → **-1**);
- `toString` is `key=value`, and when there is no key or no value what is written is `null` (Java's string concatenation), while the `gk`/`gv` column hands over "none" (written `~` in the table) — the same "none" is written differently in the two answers, and putting them on one line reads wrong;
- **`SimpleEntry.setValue` answers the old value**, and it can be set to "none" (`3=null`, hash 3);
- **`SimpleImmutableEntry.setValue` is UOE throughout and the value does not change**, but its `equals`/`hashCode`/`toString` are exactly the same as the mutable one's;
- An entry the table's entry view hands over **writes through onto the table**: after `sv:9`, `get:1` is 9, and the entry's own hash becomes 8 along with it;
- What walks out of a table is the order of registering (the second entry of `hm:1,2,3,4` is `3=4`).

Six mutation groups, all turned red (`/home/xilong/hd8t/tmp/mut_se.py`): `equals` compares only the key, the hash counts only the key, the text is joined with a colon, `setValue` answers the new value, the immutable one allows a change, and `GetKey` answers the value.

### 6.34 The state machine of ByteBuffer, compared line by line with the JDK (2026-10-26, 24 lines)

`testByteBufferViews` 15 → 17 cases. The reference oracle is the JDK 17 on this machine, `java.nio.ByteBuffer`: probe `/home/xilong/hd8t/tmp/jprobe/BB76.java` → `bb76.txt`, **all 24 lines entered the table** (plus one case that pins the character width on purpose; see below).

```
al:n     construct a buffer of n bytes                cap pos lim rem hr   the numbers it states
pos:n  lim:n      set the position / set the limit           fl rw cl mk rs       flip / rewind / clear / mark / reset
p:v  g            Put(byte) / Get()         pi gi pl gl ps gs pc gc   writing and reading of each kind of number
cp                move what has not been read to the front           dp  Duplicate         b0  back to the one that was copied
ro                AsReadOnlyBuffer
```

**23 lines the same, one by one** (`fl`/`rw`/`cl`/`mk`/`rs`, both kinds of limit refusal, reading and writing out of bounds, compact, duplicate sharing the contents while the positions are each their own, and the refusals of a read-only buffer are all right). **Line 24 differs, and it was checked out as the contract document being written wrong** (§8, item 12): `GetChar`/`PutChar` of `IByteBuffer.cdl` say "two bytes", while the implementation takes **four bytes**, and the position also advances by four. Four is the use on this side: COMO's `Char` is a code point, not Java's two-byte unit, and `remaining / 4` on the `AsCharBuffer` side has long been pinned by an existing case (`EXPECT_EQ(remaining / 4, CapacityOf(mCharBuffer))`). So what this batch **changed is the document** (four places of "two bytes" changed to four, and why is written down), plus one case that pins "four bytes": `ACharTakesFourBytesHereBecauseACharIsACodePoint`.

Six mutation groups, all turned red (`/home/xilong/hd8t/tmp/mut_bb.py`): on flip the limit is taken as the capacity, rewind does not move, reset does not move, a position past the limit is accepted anyway, a limit past the capacity is accepted anyway, and after compact the position is not moved to after what is left.

### 6.35 Several views of one byte buffer, compared line by line with the JDK (2026-10-26, 28 lines)

`testByteBufferViews` 16 → 18 cases. The reference oracle is the JDK 17 on this machine, `ByteBuffer.asIntBuffer()` / `asShortBuffer()` / `asLongBuffer()` / `asCharBuffer()` and their read-only copies: probe `/home/xilong/hd8t/tmp/jprobe/BV77.java` → `bv77.txt`, **all 28 lines entered the table**.

```
al:n           construct a buffer of n bytes              b0  back to it (leave the view)
vi vs vl vc    its int / short / long / char view (and switch over)
pv:v  gv       the current buffer writes / reads one value by its own width
g gi gl gs gc  the byte buffer's own several ways of reading
cap pos pos:n lim lim:n rem hr       the numbers the state machine states
fl rw cl                             flip / rewind / clear
ro             the read-only copy of the current buffer (and switch over)
```

**28 lines the same, one by one. No defect was caught.** Java facts that were pinned:

- A view's capacity is "what the byte buffer has **left** at this moment" divided by the width (`al:8`'s int view has capacity 2, short 4, long 1); taking an int view again at position 4 has capacity 1; **what does not divide evenly is dropped** (an int view of 9 bytes still has capacity 2);
- A view's position / limit and the byte buffer's are **each their own copy**, while the contents are **the same block**: what the view writes, read back by the byte buffer's own way of reading, is the same number (an int view writes 7, 8 → the byte buffer's `getInt` gets 7, 8; a short view writes 1, 2 → `getInt` gets 65538; a long view writes 4294967296 → `getLong` gets the same number; a char view writes 65 → `getChar` gets 65);
- A view's `flip`/`clear` change only itself (after `clear`, position 0 and the limit back at the capacity, and the byte buffer does not move);
- Two ways of saying out of bounds on a view: `lim:3` (past the capacity) answers IllegalArgumentException, the third `put` answers BufferOverflowException, and `get` after `lim:0` answers BufferUnderflowException;
- **Read-only is passed all the way down**: taking an int/short/long view again on the read-only copy of the byte buffer, writing into it answers ReadOnlyBufferException (writing again after the view's own `asReadOnlyBuffer()` does too); reading still proceeds as usual.

Four mutation groups, all turned red (`/home/xilong/hd8t/tmp/mut_bv.py`): the int view's capacity is computed as 2 bytes, the short view as 4 bytes, the long view as 4 bytes, and the view does not copy the read-only bit of the one underneath (so the view of a read-only buffer lets someone write into it).

**The "read the read-only bit" group of this batch is worth a mention**: `bb->IsReadOnly(mIsReadOnly);` inside `ByteBufferAsIntegerBuffer::Constructor` is one question that **drops the return value** (the same shape as the family of batches 70 and 71), but `IsReadOnly` on this side cannot fail, so the behavior is right; when that sentence is changed to `mIsReadOnly = false`, the four new read-only cases turn red at once, which says the check really does press on this bit.

### 6.36 `Collections::BinarySearch` filled in (2026-10-26, 2 cases)

Paired with `Sort` in §6.32: the whole tree originally also had no binary search of a **list** (`Arrays` has it on its side; the list side does not). Filled in:

```cpp
static ECode BinarySearch(IList* list, IInterface* key, IComparator* comparator, Integer& index);
```

What it answers is Java's encoding: found, it answers the position it is at; not found, it answers **-(the position where it should be inserted) - 1**, so the answer is never a position inside the list (this is how Java uses a negative to tell "none" apart). When the comparator is empty, the element's own order is used.

The expected values of the check come from the same batch of operations on the JDK 17 on this machine (probe `/home/xilong/hd8t/tmp/jprobe/BS78.java`):

```
[1,3,5,7] search 0..8   -> -1,0,-2,1,-3,2,-4,3,-5
[7,5,3,1] reverse-order search 0..8 -> -5,3,-4,2,-3,1,-2,0,-1
an empty list searches 5          -> -1
[5] searches 5 / 4 / 6    -> 0 / -1 / -2
a null list          -> NullPointerException (E_NULL_POINTER_EXCEPTION on this side)
```

Three mutation groups, all turned red (`/home/xilong/hd8t/tmp/mut_bs.py`): when not found, answer `-low` rather than `-low - 1`, the two halves are taken the other way round, and an empty list is let straight through.

### 6.37 The remaining seven tools of `Collections` filled in (2026-10-26, 5 cases)

After `Sort` in §6.32 and `BinarySearch` in §6.36, the seven most used ones of that Java set are filled in too (originally there was not one):

```cpp
static ECode Fill(IList* list, IInterface* obj);
static ECode Copy(IList* destination, IList* source);
static ECode Min(ICollection* c, IComparator* comparator, AutoPtr<IInterface>& result);
static ECode Max(ICollection* c, IComparator* comparator, AutoPtr<IInterface>& result);
static ECode Rotate(IList* list, Integer distance);
static ECode Frequency(ICollection* c, IInterface* obj, Integer& count);
static ECode Disjoint(ICollection* c1, ICollection* c2, Boolean& result);
```

Every expected value of the check comes from the same batch of operations on the JDK 17 on this machine (probe `/home/xilong/hd8t/tmp/jprobe/CU79.java`):

```
fill([1,2,3], 9)        -> 9,9,9        fill(empty) -> empty     fill(Arrays.asList) -> the array changes with it
copy([0,0,0,0], [5,6])  -> 5,6,0,0 and the length is still 4     copy([0,0], [5,6]) -> 5,6
copy([0], [5,6])        -> IndexOutOfBoundsException and [0] does not move a single character
copy(itself, itself)        -> as it was
min/max([3,1,2])        -> 1 / 3     a reverse-order comparator -> 3 / 1     empty -> NoSuchElementException
rotate([1,2,3,4], 1)    -> 4,1,2,3   -1 -> 1,2,3,4   6 -> 3,4,1,2   -9 -> 4,1,2,3   0 -> unchanged
frequency([1,2,2,3,2], 2) -> 3   not in it -> 0   empty -> 0   "none" counts as one too -> 1
disjoint({1,2},{3,4}) -> true   disjoint({1,2},{2,3}) -> false   one of them empty -> true
```

A few details copied from Java: `Copy` fills only **the front cells** of the destination, and the ones left over do not move; if the destination is shorter than the source the whole batch is refused **and not one cell is written**; `Rotate` first folds the distance back by the length and then folds it positive, then moves cell by cell in Java's "make a ring" walk (each cell is moved exactly once); `Frequency` uses `Object::Equals` (so "none" and "none" count as equal); `Disjoint` walks the smaller end and asks `Contains` of the larger end.

Six mutation groups, all turned red (`/home/xilong/hd8t/tmp/mut_cu.py`): `Fill` misses the last cell, `Copy` does not check which is longer, `Min`/`Max` are reversed, `Rotate` treats a negative as a positive, `Frequency` recognizes only one object, and `Disjoint` answers false for "one of them is empty".

### 6.38 The single-element factories of `Collections` filled in (2026-10-26, 4 cases)

Three filled in the same day as §6.37 (originally there was only `CreateSingletonMap`):

```cpp
static ECode CreateSingletonList(IInterface* obj, AutoPtr<IList>& list);
static ECode CreateSingletonSet(IInterface* obj, AutoPtr<ISet>& set);
static ECode CreateNCopies(Integer number, IInterface* obj, AutoPtr<IList>& list);
```

The method is to wrap a `CArrayList` / `CHashSet` that holds only that one with the `CreateUnmodifiable*` of §6.29 — the same, on the observable surface, as those Java classes (all of them grow on `AbstractList` / `AbstractSet`, and only allow reading); `CreateNCopies` is a read-only list of length n (on the Java side it is a virtual list that **does not really place n copies**; this side really places them, and a large n takes memory, recorded here as it is).

The expected values of the check come from the same batch of operations on the JDK 17 on this machine (probe `/home/xilong/hd8t/tmp/jprobe/SG80.java`):

```
singletonList(5)  -> length 1, get gets 5, contains(5) true / contains(null) false, toString [5]
                     hash 36 (31 + 5), add/set/remove UOE throughout, equal to "another list that holds only 5"
singletonList(null) -> length 1, contains(null) true, get gets "none", toString [null]
singleton(5)      -> length 1, contains(5) true / contains(null) false, toString [5], hash 5 (a set's hash is the sum of the elements)
                     add/remove UOE throughout; singleton(null) length 1 and contains(null) true
nCopies(3, 7)     -> [7, 7, 7], hash 36742, set answers UOE
nCopies(0, 7)     -> length 0   nCopies(-1, 7) -> IllegalArgumentException
nCopies(2, null)  -> [null, null]
```

**"None" counts as one member too** (Java's singletonList(null)/singleton(null) are both length 1, and contains(null) is true). This side lines up because both `CArrayList` and `CHashSet` accept null.

Four mutation groups, all turned red (`/home/xilong/hd8t/tmp/mut_sg.py`): a single list/set is handed over without the read-only wrap, `nCopies` refuses only -2 and below, and `nCopies` places one short of the last copy.

### 6.39 Four more filled in: `AddAll`, `ReplaceAll`, `IndexOfSubList`, `LastIndexOfSubList` (2026-10-26, 3 cases)

```cpp
static ECode AddAll(ICollection* c, Array<IInterface*>& values, Boolean* changed);
static ECode ReplaceAll(IList* list, IInterface* oldValue, IInterface* newValue, Boolean& result);
static ECode IndexOfSubList(IList* source, IList* target, Integer& index);
static ECode LastIndexOfSubList(IList* source, IList* target, Integer& index);
```

The expected values of the check come from the same batch of operations on the JDK 17 on this machine (probe `/home/xilong/hd8t/tmp/jprobe/CU81.java`):

```
addAll([1,2], 3,4) -> true, becomes 1,2,3,4          addAll(nothing given) -> false
addAll({1}, 1,2)   -> true, length 2 (1 is already there, 2 goes in)
replaceAll([1,2,1], 1, 9) -> true -> 9,2,9        replaceAll(..., 5, 0) -> false, not a single character moves
replaceAll(9, 9)          -> true (Java puts each one back anyway, and does not short-circuit because they are "the same")
replaceAll([1,~,1], ~, 7) -> true -> 1,7,1        replaceAll([1,7,1], 1, ~) -> true -> ~,7,~
find [1,2] inside [1,2,3,1,2] -> 0    find [2,3] -> 1    find [9] -> -1    find [] -> 0    the target longer than the source -> -1
find [1,9] / [1,3]      -> -1 (**the first cell matched, and what follows did not, so it does not count as standing there**)
lastIndexOf: find [1,2] -> 3    find [2,3] -> 1    find [] -> 5 (the source's length)    find [1,9] -> -1
```

**"`replaceAll(old, old)` answers true"** is worth recording: Java does not short-circuit because the new value and the old value are the same. It `set`s each one back anyway and answers "changed".

Five mutation groups, and **for the first time one group is green**: changing the loop of `StandsAt` from "compare the whole stretch" to "compare only the first cell" is still all green — because the targets in the table (`[1,2]`, `[2,3]`, `[9]`) are all **decided by the first cell**. After the two lines `[1,9]` and `[1,3]` were added (the first cell matches, and what follows does not), it turns red at once. This is the sixth time of "when a mutation does not turn red, first consider whether this family was asked", recorded here. The other four groups: `AddAll` always answers false, `ReplaceAll` only counts and does not write, `IndexOfSubList` answers -1 for "an empty target", and `LastIndexOfSubList` answers 0 for "an empty target".

### 6.40 `Collections::Shuffle` filled in (2026-10-26, 3 cases)

```cpp
static ECode Shuffle(IList* list, IRandom* rnd);
```

The walk follows Java: from **the last cell** downward, each cell is swapped with one cell picked at random from "itself and the cells in front of it" (the random object says which cell to pick). This line can give a **determined check**, because `CRandom` and `java.util.Random` are the same value by value (the reference oracle of batch 21 pinned `nextInt(bound)`): the same seed, the same string of calls, and the permutation on the two sides matches to the character.

The expected values of the check come from the same batch of operations on the JDK 17 on this machine (probe `/home/xilong/hd8t/tmp/jprobe/SH82.java`):

```
seed 42  n=1..6 -> 1 / 1,2 / 2,1,3 / 4,2,1,3 / 2,3,4,5,1 / 2,1,5,6,4,3
seed  0  n=3..6 -> 3,2,1 / 4,1,2,3 / 5,3,2,4,1 / 5,2,3,6,4,1
seed  7  n=3..6 -> 1,3,2 / 1,2,4,3 / 5,4,1,3,2 / 4,1,2,3,6,5
seed 123 n=10   -> 7,9,2,5,10,4,1,8,6,3
the same Random shuffled twice in a row (seed 42, n=5) -> 1,3,4,5,2 (the second continues along the first's random sequence)
an empty list / a list with only one -> left alone     a null list or a null random object -> NullPointerException
```

**The "shuffled twice in a row" line is the point of this batch**: it pins two things at once — the random object's sequence continues (it does not start over each time), and the shuffle itself is not the kind of fake implementation that is idempotent (one shuffle cannot be seen; two in a row show it).

Three mutation groups, all turned red (`/home/xilong/hd8t/tmp/mut_sh.py`): the last cell does not take part in the swap, the upper bound of the random number is one cell short, and the swap picks the wrong cell.

### 6.41 CLinkedList compared line by line with the JDK's java.util.LinkedList (2026-10-26, 77 lines)

`testLinkedList` 64 → 65 cases. Until now this class had only cases migrated from jsr166, and **no Java reference table**. The reference oracle is the JDK 17 on this machine, `java.util.LinkedList` (used as a list, as a queue, and as a deque at once): probe `/home/xilong/hd8t/tmp/jprobe/LL83.java` → `ll83.txt`, **all 77 lines entered the table**. The skeleton of the table is the same as the one in §6.9 (ArrayDeque) (`n`/`nc`, two ways to construct, fourteen entry points for entering and leaving at both ends, delete by value, `size`/`isEmpty`/`contains`/`clear`/`toArray`/`toString`, four forms of `addAll`, walks in the two directions and the get/remove on a walk), plus **the questions that belong to the list itself**:

```
gt:i  st:i,v  adi:i,v  rmi:i     Get / Set / Add(index) / Remove(index)
io:v  lio:v                      IndexOf / LastIndexOf
li lin lir lis lia               the list walk, Next, Remove, Set, Add
sub:f,t and ssz sget sset ssadd srm   the window and the get, write, add, and delete on it
```

**77 lines the same, one by one. No defect was caught.** A few worth recording:

- **`LinkedList` accepts "none"**: `add(null)`, `addFirst(null)`, and `offer(null)` are all accepted (the opposite of ArrayDeque), and `size` grows with them; `contains(null)`/`remove(null)` answer normally too;
- **`addAll(itself)` does not throw**: `[1]` adding itself is `[1,1]`, and `[1,2,3]` is `[1,2,3,1,2,3]` (Java 17's `LinkedList`, walked through, has no ConcurrentModificationException). The walk on this side is a snapshot, and the answers agree;
- A "none" loaded inside `addAll` is accepted too (`[1, null]`);
- An index of the list out of bounds answers IndexOutOfBoundsException (`gt:3` on three elements), while `remove()`/`getFirst()` on the queue end answer NoSuchElementException when empty;
- `Set(index)` answers the old value, and `Remove(index)` answers the old value too; `Add(index)` answers empty;
- `set`/`add`/`remove` of the list walk each follow Java's position rule (`lir` after `lin` deletes the one just handed over, and `lis` replaces that one too); `lin` again after walking to the end answers NoSuchElementException;
- A window (`subList`) is a **view**: after `sset:0,9`, the original table's `str` changes with it; when the two ends of the window are not legal, the three answers agree with Java (`2,1` → IllegalArgumentException, `-1,2` and `0,9` → IndexOutOfBoundsException);
- The order of taking values at both ends, the order of `descendingIterator`, and the order of `toArray` are all the same.

**One pitfall of the test side itself (nearly taken for a defect)**: when I ported the ArrayDeque table I copied `aa:~` as "answer the whole collection as empty (null)", while in the Java probe `~` is **a collection that holds "none"**. On the ArrayDeque machine both sides answer NPE (it does not accept "none"), so it could not be seen then; LinkedList accepts "none", so Java answers `true`/length 1, and this side answers NPE — the difference is in my interpreter, not in the implementation. After `aa:~` was changed to "a collection that holds 'none'", 77/77.

Three mutation groups, two turned red (`/home/xilong/hd8t/tmp/mut_ll.py`): `IsElementIndex` counts any index that is not negative (out of bounds becomes legal, a segmentation fault outright); walking back from the tail of the list walks one cell short; **the group that is green is equivalent**: changing `index < (mSize >> 1)` to `index + 1 < (mSize >> 1)` only changes "which end the search starts from". The node found is the same one (that is a fork that is purely about performance).


### 6.42 A typed buffer's own state machine, compared with the JDK line by line (2026-10-26, 24 lines)

`testTypedBuffers` 18 → 19 cases. What §6.34/§6.35 ask is "a byte buffer" and "a view on a byte buffer". What this batch asks is
**the ones allocated by themselves**, `IntBuffer`/`ShortBuffer`/`CharBuffer`/`LongBuffer` (the `java.nio.IntBuffer` family):
probe `/home/xilong/hd8t/tmp/jprobe/OTB84.java` → `otb84.txt`, **all 24 lines entered the table**.

```
ai:n as:n ac:n al:n   allocate n of some buffer                    b0   back to the one that made it
pv:v  gv              write / read one at its own width            dp sl ro  duplicate / slice / read-only copy (and switch over to it)
gt:i  st:i,v          get by index / write by index, both **do not move the position**            cp   compact
pos pos:n lim lim:n cap rem hr   fl rw cl mk rs
```

**The same on all 24 lines, one by one. No defect caught.** Java facts pinned:

- `gt:i`/`st:i,v` **do not move the position** (after `pos:1`, a get and a write together, and the position is still 1; what was written can be read back at that index);
- `compact` moves what has not been read to the front, moves the position to after what is left, and puts the limit back at the capacity (of 4 cells, 1 has been read → position 1, limit 4, 3 left);
- `duplicate` is **the same block of content, with its own copy of the position and the limit** (the copy writes in at position 1, and going back to the original, it can be read after flip);
- `slice` starts at **the current position**, and the capacity is what is left; writing into the slice is writing into the original's index (a slice at `pos:2` writes 3 → the original buffer's `gt:2` gets 3);
- a write on the read-only copy answers ReadOnlyBufferException, and a read is as usual;
- the two kinds of out-of-bounds (write again when full, BufferOverflowException; read again when empty, BufferUnderflowException), `pos:5` and `lim:5`/`lim:-1` answer IAE, and `reset` with no mark answers InvalidMarkException;
- each of the four widths holds on its own (`cap` of int/long/short/char, and the number it wrote in itself); an empty buffer has `cap`/`lim`/`rem` all 0, and `hr` false.

All 3 mutation groups turned red (`/home/xilong/hd8t/tmp/mut_otb.py`): after compact the position is not moved to after what is left,
a slice does not count the current position into its start, and a read by index past the limit still reads.

### 6.43 A LinkedHashMap stored as "the last one read is last", compared with the JDK line by line (2026-10-26, 13 lines)

`testLinkedHashMap` 24 → 25 cases. The cases this kind had before ask the insertion-order half. **Access order** (
`new LinkedHashMap<>(16, 0.75f, true)`, one read moves that pair to the end) was mentioned only twice. The reference oracle is the local
JDK 17: probe `/home/xilong/hd8t/tmp/jprobe/LHO85.java` → `lho85.txt`, **all 13 lines entered the table**. Every row of this table
asks **the order of the keys** (the answer is written `1,2,3`), because that is the only thing access order makes visible.

```
m / p          make one "last read is last" / one ordinary one          ord   the key order now
mp:k,v  put    get:k read        pia:k,v  putIfAbsent (answers the old value / "none")
ck:k  cv:v      containsKey / containsValue                      rm:k  delete (answers the old value / "none")
```

**The same on all 13 lines, one by one. No defect caught.** Java facts pinned:

- one `get` that reads a pair moves that pair to the end (after reading 1 from `1,2,3` it is `2,3,1`);
- **`get` of a key that is not in it moves nothing** (after `get:9` the order is as it was);
- **`put` of a key that is already there also moves it to the end** (after `mp:3,31` it is still `1,2,3`, because 3 was already last; another `mp:1,11`
  becomes `2,3,1`);
- **`putIfAbsent` still moves when it hits a key that is already there** (Java's default implementation does one `get` first, and that one moves it), and when it hits
  a key that does not exist it adds the new one at the end;
- `containsKey`/`containsValue` **do not move**; after `remove`, putting it again adds it at the end;
- **the ordinary table (insertion order), given the same `get`/`put`, does not move a single step** — this is line 12 of the same table,
  used to separate "access order on" from "not on".

All 3 mutation groups turned red (`/home/xilong/hd8t/tmp/mut_lho.py`): the pair that was read is not moved to the end, a table with access order
off moves along with it, and reading a key that does not exist moves some other pair.

### 6.44 A LinkedHashMap with a cap, that drops the pair unread the longest once it is full (2026-10-26, 10 lines)

`testLinkedHashMap` 25 → 26 cases. §6.43 asks how access order is arranged. This batch asks the other half of it: **
`removeEldestEntry`** (the fixed way Java writes a "least recently read" cache — the subclass answers `size() > cap`). The reference oracle is
the local JDK 17: probe `/home/xilong/hd8t/tmp/jprobe/LRU86T.java` → `lru86.txt`, **all 10 lines entered the table**.

This side likewise uses a subclass (`CappedMap : public LinkedHashMap`, overriding `RemoveEldestEntry` to answer `size() > cap`),
corresponding one to one with the anonymous subclass in the Java probe. **There is one subclassing pitfall here**: `LinkedHashMap` at this layer does not implement
`ICloneable::Clone` (that is something only a coclass has), so the subclass must supply one itself (what this batch supplied answers UOE in every case),
or else `new CappedMap(...)` does not compile — the compiler only says "an abstract class cannot be new'd".

```
c:cap          make a table with cap cap (last read is last + drop the oldest when full)
mp:k,v get:k pia:k,v rm:k   same as §6.43       ord  key order      sz  how many pairs
```

**The same on all 10 lines, one by one. No defect caught.** Java facts pinned:

- once full, every pair added drops **the pair unread the longest** (add 4 to `1,2,3` → `2,3,4`, and `get:1` answers "none");
- one read does not trigger a drop (after `get:2` there are still three pairs, only the order becomes `3,4,2`);
- **replacing a key that is already there does not drop** (after `mp:5,51` there are still three pairs, and `get:5` gets 51);
- **`putIfAbsent` hitting a key that is already there also does not drop** (it only moves it to the end); reading a key that is not in it does not move anything either;
- delete one pair and add one pair, and what is dropped is the oldest pair at that time (after `rm:4`, `mp:6,60` → `2,5,6`);
- when the cap is more than what is actually there, not one pair is dropped (`c:10`, two pairs are two pairs).

All 3 mutation groups turned red (`/home/xilong/hd8t/tmp/mut_lru.py`): never drop, drop the newest pair rather than the oldest,
and every table drops one pair on every insert (change the default `RemoveEldestEntry` to `true`).

### 6.45 Order, sameness, and hash of a pair of typed buffers, compared with the JDK line by line (2026-10-27, 45 lines)

`testTypedBuffers` 19 → 20 cases. §6.42 asks one buffer's own state machine. This table asks the relation **between two** buffers:
`hashCode`, `equals`, `compareTo`, a few lines each for six types (`IntBuffer`/`ShortBuffer`/`CharBuffer`/`LongBuffer`/
`FloatBuffer`/`DoubleBuffer`). The reference oracle is the local JDK 17: probe
`/home/xilong/hd8t/tmp/jprobe/TBH87.java` → `tbh87.txt`, **all 45 lines entered the table**.

```
one row:  kind|bitsA|bitsB|at      kind is one of i s c l f d, at is each buffer's own position
answers:  hashA|hashB|equals|compare     compare writes only the sign (-1 / 0 / 1)
```

Numbers are **written by bits** throughout (hexadecimal): only that way do float and double put NaN, and signed zero, in the same meaning on both sides.

**Before the change, 19 of 45 lines were red. After the change, 45/45. Four defects:**

1. `IntegerBuffer::CompareTo` takes **the difference** as the answer (`Integer cmp = thisiv - otheriv;`). The difference wraps:
   `2147483647` against `-1` differs to `-2147483648`, and **the sign is reversed**; `-2147483648` against `1` reverses the same way.
2. `LongBuffer::CompareTo` is likewise a difference, and **the difference is a Long taken into an Integer**:
   `4294967296` against `0` is truncated to 0, so it answers "**the same**"; `2^48` against `0` also answers 0.
3. `DoubleBuffer::CompareTo` hands the two numbers straight to `Math::Compare`, and that is the semantics of `Double.compare`
   — **a bitwise comparison separates `0.0` from `-0.0`**. Java's `DoubleBuffer.compareTo` skips first when `x == y`,
   and asks the bits only when "one of them is not a number", so `0.0` against `-0.0` answers **0** (not 1).
4. `GetHashCode` of `FloatBuffer`/`DoubleBuffer` narrows with `static_cast<Integer>(f)`. In C++, NaN
   and a number outside the int range are **undefined**, and this machine answers `INT_MIN`; Java's narrowing is **specified**: not-a-number answers 0,
   and too wide answers one end or the other. So on NaN and `±Infinity`, `2^32`, `2^64`, the hash differs by a whole int.

Both of the first two fixes are **compare only which is larger, not the difference** (`(a < b) ? -1 : ((a > b) ? 1 : 0)`), the same,
character for character, as Java's `Integer.compare`/`Long.compare`; the third puts `x == y` before the bitwise comparison; the fourth adds, in each file,
a `NarrowedToAnInteger` (not-a-number answers 0, `>= 2^31` answers `MAX_VALUE`, `<= -2^31` answers `MIN_VALUE`).

**One conjecture the reference values rejected (do not guess it again)**: I originally thought `FloatBuffer.hashCode` used `Float.floatToIntBits`
(the way `Float.hashCode()` is written), so the fractions in the hash table would differ from the narrowed result — **what Java actually uses is the plain narrowing
`(int)get(i)`**, and `LongBuffer`/`DoubleBuffer` are the same. Measured: `1.5f` answers 32 (= 31 + 1), `1.5` answers 32,
and `2^32` as a long answers 31. So this family **should only fix "the semantics of narrowing", and must not be changed to bitwise**.

Java facts pinned:

- `compareTo` promises only **the sign**, and the tail answers the difference of `remaining` (`[1]` against `[1,2]` answers -1);
- `FloatBuffer.compareTo` and `DoubleBuffer.compareTo` both skip on `x == y` first, so **`±0.0` are equal to each other**,
  while `Float.compare`/`Double.compare` separate them — **which kind each of the two classes should follow** cannot be copied from the other;
- NaN equals NaN (compare answers 0, `equals` answers true), and NaN against a number answers that NaN is greater;
- `equals` and `hashCode` both look only at the stretch from `position()` to `limit()` (after `pos:1`, both have changed).

All 15 mutation groups turned red (`/home/xilong/hd8t/tmp/mut_tbh87.py`): both `CompareTo` changed back to a difference, the hash of `LongBuffer`
folds the high half, the ±0 line of `DoubleBuffer` is removed, both `GetHashCode` changed back to `static_cast` or changed to bitwise,
the hash start of `FloatBuffer` changed to 2, `equals` changed to a bitwise comparison, `Compare` answers 1 for two NaNs, and the tail changed to answer 0.

**One place of the same family, not changed in this batch**: `CFloat::IntegerValue`/`CDouble::IntegerValue` (Java's
`Float.intValue`/`Double.intValue`) are also `static_cast<Integer>(mValue)`, and NaN and an out-of-range number likewise
land on undefined. It belongs to the surface of the wrapper-class batch (`testFloat`/`testDouble`). It was not touched this time, and is recorded here as a clue.

### 6.46 Reading and writing of two data streams, compared with the JDK line by line (2026-10-27, 79 lines)

`testDataStream` 28 → 29 cases. This directory used to be all handwritten cases, with no reference-value table. This batch writes
the whole surface of `DataOutputStream`/`DataInputStream` as 79 lines: the bytes written out, the answer of each read,
and which one is rejected. The reference oracle is the local JDK 17, probe `/home/xilong/hd8t/tmp/jprobe/DS88.java` → `ds88.txt`.

```
n                     a new pair of streams, nothing written yet        rs:1a2b      open an input stream on these bytes
wb wy ws wc wi wl wf:bits wd:bits                    write one number once
wys:65,66  wcs:65,66  write by code point                    wu:65,66     write UTF by code point
wur:n,cp              write UTF of n cp            sz / hex      how many bytes were written / the bytes written out
rw                    open an input stream on the bytes already written        rb ruy rsh ruc rch ri rl rf rd rut
rfu:n  sk:n           readFully / skipBytes
compare writes only the sign (this table has none), an exception is written !Name
```

**One real deviation (4 lines red before the change, 79/79 after)**: `WriteChars` and `WriteBytes` go through
`s.GetChar(i)` plus `s.GetLength()`, and on this side `Char` is a **code point** and `GetLength()` is a **code-point count**,
so U+1F600 is treated as one character and written as two bytes; Java's String is UTF-16, and the same text is two characters,
`writeChars` writes four bytes (`D800 DC00`), and `writeBytes` writes two bytes (`00 00`). The fix is that both places go through
`s.GetUTF16Chars()`, and both how many bytes are written and `IncCount` are counted in UTF-16 units. Comparison before the change:

- `wcs:65536` answers `0000` (should be `d800dc00`), `wys:65536` answers `00` (should be `0000`);
- `wcs:1114111` answers `ffff` (should be `dbffdfff`), `wys:233,65536` answers `e900` (should be `e90000`).

Java facts pinned (the write side):

- `writeBoolean` writes `01` for any non-zero;
- `writeBytes` drops the high eight bits (`256` → `00`, `321` → `41`);
- `writeUTF` is modified UTF-8: NUL is written as the two bytes `C0 80`, a supplementary character is two three-byte sequences,
  and when the length exceeds 65535 bytes it answers `UTFDataFormatException` and **does not write a single byte** (exactly 65535 is allowed);
- `size()` counts only the bytes that were actually written out.

Pinned (the read side):

- `readBoolean` is true for non-zero; `readUnsignedByte`/`readUnsignedShort` do not drop the sign bit;
- when `readFully` is not filled it answers `EOFException`, but **the bytes already read stay in the buffer**;
- `skipBytes` of a negative answers 0, and past the end it skips only what is left;
- `readUTF` accepts both kinds of NUL, `00` and `C0 80`, accepts an overlong encoding (`C1 BF` → `7f`), **rejects the four-byte form** (`F0…`),
  rejects a lone continuation byte (`80`), rejects a length that does not match (`0001 C0 80`), and rejects a truncated sequence.

**One difference recorded (not changed, not this layer's business)**: a `String` on this side is a sequence of code points, and `GetByteSize` answers 0 for
`U+D800..U+DFFF`, so `readUTF` of a lone surrogate (`0003 EDA080`) gets **an empty string**, while Java
leaves a character `d800`. Changing it would mean changing the design of `String` (it holds only complete code points). Recorded here as a clue.

All 17 mutation groups turned red (`/home/xilong/hd8t/tmp/mut_ds88.py`): `writeBoolean` always writes 0,
the byte order of `writeShort`/`writeInt`/`writeLong` is reversed, `writeFloat` is written as a double's bits,
`writeBytes` takes the high byte, `writeChars` goes back to counting by code point, NUL in `writeUTF` is written as one byte,
a supplementary character is counted as three bytes, the limit is changed to 65536, `readUnsignedByte`/`Short` carry a sign, `readBoolean` is inverted,
`skipBytes` answers the count the caller asked for, `readFully` does not report on seeing EOF, `readUTF` accepts a byte with a leading `10`,
and `readUTF` no longer folds surrogate pairs.

### 6.47 Encoding and decoding of base64, compared with the JDK line by line (2026-10-27, 73 lines)

`testBase64` 17 → 18 cases. This directory used to have only handwritten cases. This batch writes the encoding and decoding of the three schemes (basic, URL-safe, MIME)
as 73 lines, and **every answer is written as hexadecimal bytes** — that way a line separator is visible as two bytes,
with no fight against the newline inside a string. The reference oracle is the local JDK 17, probe
`/home/xilong/hd8t/tmp/jprobe/B6489.java` → `b6489.txt`.

```
e:kind|hex      encode those bytes        d:kind|hex      decode those bytes as text
kind: b basic  u URL-safe  m MIME  n basic without padding  q URL without padding
      w MIME(8, "\n")  x MIME(76, "\r\n")  y MIME(1, "\n")  z MIME(-1, "\n")
      v MIME(4, "A")  t MIME(7, "\n")
```

**The same on all 73 lines, one by one. No defect caught.** Pinned:

- encoding: an empty input answers empty; the padding for one, two, and three leftover bytes is `==`, `=`, and none; URL-safe uses `-_` rather than `+/`;
  `withoutPadding` removes the padding but the byte count does not change; MIME breaks a line every 76 characters, uses CRLF, and **does not break after the last line**;
  exactly 57 bytes (76 characters) does not break a line, 58 bytes does break, and 114 bytes break once;
- **the MIME line-break length is floored to a multiple of 4**: `getMimeEncoder(7)` is actually 4, and `getMimeEncoder(1)` and `(-1)`
  both do not break lines (the former is `1 >> 2 << 2 == 0`, the latter takes RFC4648), and `getMimeEncoder(4, "A")` cannot be constructed;
- decoding: padding may be present or absent (`Zg` and `Zg==` both get `f`), but **one `=` with two characters** (`Zg=`) is IAE,
  anything after `=` is IAE, only one character left (`Zm9vY`) is IAE, more than two `=` is IAE,
  and trailing bits that are not zero are ignored anyway (`Zh` gets `f`);
- basic decoding **rejects** a byte outside the alphabet (a newline, `!`, `-`, `_`), URL decoding **rejects** `+` and `/`,
  MIME decoding **skips** any byte outside the alphabet (a newline, `\r\n`, `!`, `-`, a space),
  and even skips those on the tail after `=` (`Zg==!` gets `f`; the same string under basic decoding is IAE).

All 10 mutation groups are non-green (`/home/xilong/hd8t/tmp/mut_b6489.py`). Of them, the group **"the line-break length is not floored to a multiple of 4"**
**runs forever** (lineMax=1 → every segment holds 0 bytes, and `sp` does not advance), so that flooring is not only alignment.
It is also what lets the loop move forward.

### 6.48 Arithmetic and notation of BigDecimal, compared with the JDK line by line (2026-10-27, 74 lines)

`testBigDecimal` 48 → 49 cases, `testBigInteger` 67 → 68 cases. The BigDecimal directory used to have only handwritten
cases, and no reference-value table. This batch writes arithmetic, rounding, scale, conversion, and E notation as 74 lines. Each step answers
"text # scale # sign # unscaled value". The reference oracle is the local JDK 17, probe
`/home/xilong/hd8t/tmp/jprobe/BD90.java` → `bd90.txt`.

```
n:1.5            make a number (nmc goes through MathContext)        add/sub/mul/div:another number (one with mc is addmc:number,precision)
divr:3,HALF_UP   divide(divisor, RoundingMode)         divs:3,2,HALF_UP   divide(divisor, scale, mode)
divi/divimc      divide to an integer                             rem / divrem       remainder / quotient and remainder
neg/abs/plus     ones with mc re-round                     pow:2 (powmc:2,3)
set:2 / sets:2,UP / setu:2 / round:2,UP               scale
strip / mpl:n / mpr:n / sbp:n                        stripTrailingZeros / move the point / scaleByPowerOfTen
tointexact / lexact / sexact / tobigint              exact conversion
cmp / eq / max / min  prec / ulp / scale / unscaled / signum / plain / eng
```

**Four real deviations.**

**One (the heaviest: the process segmentation-faults directly)**: `BigInteger` has six methods that **write the out-parameter first, then read `this`** —
`ShiftLeft`, `Multiply`, `Pow`, `ModInverse`, `Mod`, and `BitLevel::ShiftRight`. The out-parameter can be
`this` itself (in this port, `p = p.shiftLeft(n)` is written `p->ShiftLeft(n, p)`). Once they alias,
what `value = nullptr` releases is the last reference, and the following `GetBigInt()` reads memory already released.
The symptom is that the exact division `1 / 4` is rc=139 on the release tree, with not even a summary line (it reaches
`q->ShiftRight(k, q)` inside `BigDecimal::Divide`). The fix: compute what is to be handed over into a local first, then write the out-parameter.

**Two**: `ToEngineeringString` does not write a single digit — it builds an empty StringBuilder, and only inserts a decimal point,
padding zeros, and `E` into it, and never appends the digit string of the unscaled value. So a number whose scale is not 0 all answer a nearly empty string
(`1E+3` answers an empty string). A number of scale 0 takes the early-return branch, and not one existing case went red.

**Three**: `movePointLeft`/`movePointRight` keep a negative scale — `1.5`.movePointRight(2) answers `1.5E+2`
(unscaled 15, scale -1). Java answers `150` (scale 0). The rule is that the point can only move among digits that already exist; past that, the
digits are multiplied out and the scale goes back to 0. `scaleByPowerOfTen` is the **only** one that keeps a negative scale. One more: moving 0 places changes
nothing (`1E+3`.movePointLeft(0) is still `1E+3`).

**Four**: `ModInverse` on a pair that is not invertible **answers 0 and says it succeeded** (`CHECK(0)` when `BN_mod_inverse` fails is
a no-op on the release tree, and hands over a zero that was constructed but never filled). Java throws `ArithmeticException`. The fix is
`BigInt::ModInverse` answers `nullptr` on failure, and `BigInteger::ModInverse` answers `E_ARITHMETIC_EXCEPTION`.

**Two existing assertion tables were changed (disclosed)**: of the 172 lines of `kMovePointLeftCases` and `kMovePointRightCases` together,
77 lines had expectations locked to that old behavior of the third item. They were pushed through once more on the same reference oracle (the probe `MoveCases.java` reads exactly the inputs
of these two tables).

Java facts pinned (to be used again when writing tests of the same kind):

- `toString` uses E notation when the scale is negative, and the scale may be negative (`1e10` is `1E+10`, scale -10);
- `0.00` and `0` are not the same number (the scale and the unscaled value both differ);
- the scale of `add`/`sub` takes the larger one, `mul` takes the sum of the two, and an exact `div` takes the quotient's own scale;
- the scale of `divide(divisor, roundingMode)` is **the dividend's** (`1/3 HALF_UP` answers `0`, scale 0);
- `divideToIntegralValue` ignores MathContext; `negate(MC)`/`abs(MC)`/`plus(MC)` re-round to the precision;
- `setScale` with no mode answers `ArithmeticException` for one that needs rounding, and `UNNECESSARY` succeeds only when rounding really is not
  needed; the scale of `ulp` is its own scale;
- `max`/`min` answer `this` when the two are equal (`1.0 max 1` is still `1.0`), while `equals` holds `1.0` and `1`
  unequal, and `compareTo` holds them equal.

11 mutation groups, 10 non-green (`/home/xilong/hd8t/tmp/mut_bd90.py`). **Group 11 (BitLevel releases first and reads after)
does not turn red on the release tree**: that memory was just released and has not been reused, so the sign that is read is still the old value, and only ASan can catch it —
its fix is the same shape as ShiftLeft, but there is no check. Recorded here as it is.

### 6.49 The whole interface surface of BigInteger, compared with the JDK line by line (2026-10-27, 152 lines)

`testBigInteger` 68 → 69 cases. The 68 cases this directory had were all handwritten assertion tables, with no reference-value table. This batch asked the interface
surface the whole way through. The reference oracle is the local JDK 17 (probe `/home/xilong/hd8t/tmp/jprobe/BI91.java` → `bi91.txt`),
generator `/home/xilong/hd8t/tmp/append_bi91.py`, mutations `/home/xilong/hd8t/tmp/mut_bi91.py`.

```
n:...  nb:hex  nB:sign:hex     three ways to construct (decimal / two's-complement bytes / sign+magnitude), n:x,16 by radix
add/sub/mul/div/rem/divrem      arithmetic                          and/or/xor/andnot/gcd
mod/modinv/modpow               the modulus family                        max/min/cmp/eq
neg/abs/not  pow:n  sl:n/sr:n   unary and shifts                    set/clr/flip/test:n
sign/bl/bc/lsb/ivx/bytes        queries                          s:radix written out by radix
ipp:certainty / npp             the two prime questions
```

**The same on all 152 lines, one by one. No defect caught** — batch 90 already fixed the bulk of this family (the segmentation fault of six methods that write the out-parameter
first and then read this, and `ModInverse` answering 0 for a pair that is not invertible). Java facts pinned:

- `toByteArray` is the minimal two's-complement representation: 255 answers `ff` (one byte), -255 answers `ff00` (two), 0 answers `00`
  (one), and a magnitude of 2^128 answers 129 bytes;
- a new `BigInteger("+1")` is accepted; an empty string, a leading space, a character outside the radix, and a radix out of range (1 or 37) are
  `NumberFormatException`;
- the sign+magnitude constructor answers 0 for "a zero sign with a zero magnitude", and also answers 0 for "negative zero";
- division truncates toward zero, and the remainder has the same sign as the dividend; `mod` is defined only for a positive modulus (`17 mod -5` is
  `ArithmeticException`), which differs from `remainder` (`-17 rem 5 = -2`, while `-17 mod 5 = 3`);
- `modpow` is defined only for a positive modulus; `5 modpow 0 (mod 1) = 0` (when the modulus is 1, it is 0 in every case);
- a negative exponent of `pow` is `ArithmeticException`; `1 pow 1000000` does not have to be computed for real (bitLength=1);
- a negative `shiftLeft` is `shiftRight` the other way; `shiftRight` of a negative is by two's complement (`-1 sr 100 = -1`);
- `testBit` on a negative is by two's-complement bits (every bit of `-1` is 1); `set/clear/flip` on a negative index is
  `ArithmeticException`;
- `isProbablePrime` answers true in every case for `certainty<=0` (0, 1, and a negative count too); a negative has no next prime
  (`ArithmeticException`), and the next after 1 is 2;
- `getLowestSetBit` answers -1 for 0; `bitCount` on a negative counts "the difference from the `2^k-1` of the same length".

**10 mutation groups, 8 red, and 2 confirmed non-defects**:

- "still green after the check of `Mod` against a non-positive modulus is removed" — **there is another layer under the defensive check** (`BigInt::Modulus`
  itself answers `ArithmeticException` once more), the same family as batches 48 and 49, met for the fifth time;
- "the `n==0` early return of `ShiftLeft` is removed" — truly equivalent (merged with the sign==0 early return, and the answers on both sides are the same).

**A note on the signatures**: every out-value on `IBigInteger.cdl` is `[out] IBigInteger&&` (`AutoPtr<IBigInteger>&`),
and only `ToByteArray` is `[out, callee]` (`Array<Byte>**`, and `delete` after receiving it). `DivideAndRemainder`
is `[out, callee] Array<IBigInteger*>*`. `ToString(radix, String&)` takes a reference. `Equals/GetHashCode`
**are not on the interface** (they are at the `Object` layer, by Java's object semantics), and comparison goes through `IComparable::Probe`.
`IntegerValueExact` is the only exact conversion that can still be asked after batch 90 (`LongValueExact` is on `INumber`).

### 6.50 The whole interface surface of FDBigInteger, compared line by line with that Android Java (2026-10-27, 58 lines)

`testFDBigInteger` 29 → 30 cases. The 29 cases this directory had were handwritten assertions, with no reference-value table. This batch asked all 12
methods, together with the three ways to construct, the whole way through.

**Reference oracle (the 18th machine)**: `libcore/ojluni/src/main/java/sun/misc/FDBigInteger.java` (the same code as
`jdk.internal.math.FDBigInteger`). It imports only `java.math.BigInteger` and
`java.util.Arrays`, **but the package name collides with the `jdk.unsupported` module** — a direct `javac` reports
`package exists in another module: jdk.unsupported`. Changing `package` to `and17.sun.misc`
makes it compile (not one more character has to be moved). Directory `/home/xilong/hd8t/tmp/jprobe/and17/`, probe `FD92.java`
→ `fd92.txt` (58 lines), generator `/home/xilong/hd8t/tmp/append_fd92.py`, mutations
`/home/xilong/hd8t/tmp/mut_fd92.py` (12 groups, all turned red).

```
mk:seed_digits_first_count   construct by digits (a seed + a string of decimal digits, hex packed as ASCII)
vp:p5_p2 / vm:seed_p5_p2     valueOfPow52 / valueOfMulPow52
sl:n / md / mp:p5_p2         leftShift (decimal n) / multBy10 / multByPow52
lis:made / ris:made          the two in-place subtractions        qri:made    one step of quoRemIteration
cmp:made / cmpv:p5_p2 / cp52:p5_p2 / aac:a/b  four ways to compare (aac is addAndCmp)
nb / hx / tb / dec / mi        normalization bias / hexadecimal / to BigInteger / decimal / make immutable
```

**The same on all 58 lines, one by one. No defect caught.** A few places pinned:

- `toHexString` pads each word out to eight digits, **low order first**; the offset pads zeros by whole words (`123` shifted left 32 bits answers
  `0000007b00000000`);
- the offset of `toBigInteger` is "whole words", that is `offset*32` bits (changing 32 to 16 goes red at once);
- `getNormalizationBias` has two branches: fewer than four leading zeros answers `28 + zeros`, otherwise `zeros - 4`.
  The first branch is reached only when "the top word is nearly full" (`0xffffffff` answers 28, `0x3fffffff` answers 30,
  `0x0fffffff` answers 0); **a zero value answers `IllegalArgumentException`** (the sentence in the log,
  `Zero value cannot be normalized`, is this branch);
- `cmpPow52` compares bit by bit only in the tier where "the number of words is exactly equal". One word more or one word less answers 1 / -1 directly
  (only `p2=0x20` and `0x1f` ask that tier);
- **`rightInplaceSub` writes the difference into the subtrahend and hands it back, and `this` does not move a single word**; `leftInplaceSub`
  writes into `this`. Both have to make the run **stop in place**, and only the `dec` that follows closely shows this difference —
  the first version followed the return value, and the whole family was false red;
- after `makeImmutable`, `leftShift` always makes another one (what is handed back is not itself). When mutable, the same object is handed back as it is
  (the two columns `same` and `-` in the table are this line);
- an in-place left shift advances by "words": `sl:32` takes the `bitcount==0` branch (when immutable, `offset + wordcount`),
  and `sl:40` takes the bit-by-bit branch;
- the two fields of `mk`, "the first digit" and "how many digits", are written in hexadecimal — a count of ten or more digits has to be written `_0_a`,
  and writing `_0_10` is hexadecimal 16. Java throws `ArrayIndexOutOfBoundsException` directly.

**All 12 mutation groups turned red. There is no equivalent mutation**: the bias formula, hexadecimal padding, the shift of `toBigInteger`,
an immutable left shift dropping a word, multiply-by-ten using nine, the tier of `cmpPow52`, the empty case of `addAndCmp`, the small-value answer of `quoRemIteration`,
`makeImmutable` doing nothing, a digit read one place off, the borrow sign of `leftInplaceSub`,
and `TrimLeadingZeros` not trimming.

**Four lessons that "only an added line can ask"** (the first version was 8 red and 4 green, all because the table had not asked that family): the
`28+zeros` branch of bias, the "equal word count" tier of `cmpPow52`, an immutable whole-word left shift, and a borrow across words —
after one or two spec lines were added for each, they turned red at once. **When a mutation does not turn red, first ask "was this family asked"**, the same sentence as batches 60 and
61.

**Three pitfalls of my own while writing the probe** (none of them is a defect of the implementation; one round was run for nothing):

- **storing the raw pointer inside an `AutoPtr` into the "current value"**: the temporary `AutoPtr` of `cur = FDBigInteger::ValueOfPow52(...)`
  releases the object as soon as it is destroyed, and the later steps read memory already released (lines 0–9 happened
  to still be right, and line 10 was a segmentation fault). The interpreter's running value **uses `AutoPtr` the whole way**;
- **the argument of `sl` is decimal on the Java side, and the families `vp`/`vm`/`cmp`/… are hexadecimal**: at first I read all of them as hexadecimal,
  so `sl:20` became a shift of 32 bits and `sl:28` became a shift of 40 bits, and the whole family was false red;
- **`vm` (three fields) cannot go through the four-field parser first**: that answers `!NumberFormatException` and clears the running value
  to empty, and every later step then answers NPE.

### 6.51 The digit surface that FloatingDecimal writes out, compared line by line with that Android Java (2026-10-27, 483 lines)

`testFloatingDecimal` 4 → 5 cases. The 4 cases this directory had ask "what is read in" (the results of `ParseDouble`/`ParseFloat`
by bits) and "what is written out" (the text of `ToFormatString`). **Not one of the digit surface was asked**: the digit string,
the decimal-point exponent, and the four flags.

**Reference oracle (the 19th machine, on the same base as the 18th)**: Android's `sun/misc/FloatingDecimal.java`
plus `DoubleConsts.java` and `FloatConsts.java` (all three are under `sun/misc`, and changing the package name to
`and17.sun.misc` makes them compile; `FloatingDecimal` itself imports only `java.util.Arrays` and
`java.util.regex.*`, but the body uses `DoubleConsts`/`FloatConsts`). Probe
`/home/xilong/hd8t/tmp/jprobe/and17/FD93.java` → `fd93.txt` (793 lines: double 483 +
float 310). Generator `/home/xilong/hd8t/tmp/append_fd93.py`, mutations
`/home/xilong/hd8t/tmp/mut_fd93.py` (9 groups, all turned red).

**The values are the 483 doubles of the two write-out tables already in the directory** (the reference oracle eats the hexadecimal writing of those bits directly),
and each value asks eight things:

```
t  toJavaFormatString        e  getDecimalExponent      d  the digit string      n  how many digits
g  isNegative                x  isExceptional          u  digitsRoundedUp
c  decimalDigitsExact
```

**The same on all 483 lines, one by one.** Before the change only three lines differed (see §5.37: exceptional values are the only defect of this batch). Java facts pinned:

- the four questions about an exceptional value (`Infinity`/`-Infinity`/`NaN`) are `IllegalArgumentException` in every case, while
  `toJavaFormatString`, `isNegative`, and `isExceptional` answer as usual;
- the digit string of zero and of negative zero is `"0"`, the count is 1, the exponent is 0, and `isNegative` is true only for negative zero;
- the smallest subnormal (the `1` bit) answers `4.9E-324`, exponent `-323`, digits `49`, two digits,
  and **`digitsRoundedUp` is false and `decimalDigitsExact` is also false** (this is the earliest example:
  the text is the shortest, but the digits are only the nearest number);
- the "how many digits" in the digit string are filled by `getDigits` into **the array the caller gives**, and it returns how many were filled —
  `BinaryToASCIIBuffer::GetDigits` on this side is exactly `digits.Copy(...)`, the same convention as Java;
  **so the test must give a long enough array first** (the first version passed an empty array, and all 483 lines were false red on "the digit string is empty but the count
  is not small", which at a glance looks like the implementation never wrote it in).

**Two "cannot be asked", recorded as they are**:

1. **the float half**: `getBinaryToASCIIConverter(float)` on the Java side and the same-named method of this library
   are both private, so the digit surface of a single-precision value cannot be reached on either side. Only double is asked;
2. **the `AppendTo` column**: it wants an `IAppendable`, and this test directory, by design, has no cdlc client
   stub (`CMakeLists.txt` says "No cdlc client stub is generated"), so the generated header of
   `CStringBuilder` cannot be had (it exists only in `system/entrypoint` and in each test's own generated directory).
   The missing column is, across the 483 lines on the Java side, **character for character the same** as `toJavaFormatString`
   (`toJavaFormatString` itself is `appendTo` and then taking the text), so it does not affect the judgment.

### 6.52 The two boxes, double and float, compared with Java line by line (2026-10-27, 41 + 32 lines)

`testDouble` 19 → 20 cases, `testFloat` 19 → 21 cases. The 19 cases each of these two directories had were handwritten assertions,
with no reference-value table. This batch asked both the "value" surface and the "paired values" surface.

The reference oracle is the local JDK 17 (`java.lang.Double` / `java.lang.Float`, probe
`/home/xilong/tmp/jprobe/D94.java` → `d94.txt`). Each value asks fourteen things:

```
t  toString                h  toHexString            n/i/f  isNaN / isInfinite / isFinite
b  doubleToLongBits        r  doubleToRawLongBits    c  hashCode
by/sh/i/l  byteValue / shortValue / intValue / longValue
fl/dv      the boxed floatValue (the raw bits of a float) / doubleValue (the raw bits)
eh         the box's own hashCode
```

Each pair of values asks four things: the raw bits of `max` / `min` / `sum`, and the order of `compare`.

**The values are all corners**: ±0, ±1, MAX/MIN, the smallest normal, the largest subnormal, the smallest subnormal (signed), ±inf,
three NaNs (the canonical one, the signed `fff8…`, the payload `7ff0000000000001`), 2^53 and 2^53+2,
1e-300, 1e300, 1e21 (E notation), 1e7, 1/3. The pairs ask "NaN with anyone is NaN", "the sum of ±0",
and "(+inf) + (-inf) is NaN".

**After the change, the 41 + 32 lines are the same one by one.** Before the change, 7 double lines and 1 float line were red, all the narrowing of §5.38.
Java facts pinned:

- narrowing of a box: `(byte)1.797e308 = -1`, `(short) = -1`, `(int) = MAX`, `(long) = MAX`;
  all four of `NaN` are 0; `intValue` of `2^53` also saturates to MAX;
- `Double.hashCode` is `bits ^ (bits >>> 32)` (so `-0.0` is `-2147483648`,
  and `NaN` is `2146959360`); `Float.hashCode` is those 32 bits themselves;
- `toHexString` is written `0x1.0p53` / `-0x1.0p0` (negative zero carries a sign) / `0x1.fffffffffffffp1023`;
- `max(NaN, x) = NaN`, `min(NaN, x) = NaN`, `sum(+inf, -inf) = NaN`,
  `compare(-0.0, 0.0) = -1`, while `compare(0.0, -0.0) = 1`.

**One deviation filed (not a defect, pinned by one case written on its own)**: `Float.toString` for the smallest normal
(`0x00800000`) is written by Java as nine digits `1.17549435E-38`, and by this library as eight digits `1.1754944E-38`. The eight digits also read back as
the same value (Java's `Float.parseFloat` answers `0x00800000` for all three of `1.1754944E-38`, `1.1754943E-38`,
and `1.17549435E-38`). That Android `FloatingDecimal` also writes nine digits,
which says this is a difference of dtoa in the port, and not a difference of Java versions. That value was therefore taken out of the table, and another case
`TheSmallestNormalIsWrittenWithEightDigits` asserts the eight digits this library writes now, and reads them back —
a change on either side goes red. **The existing write-out table of 310 floats in the directory is the same one by one**, which says this difference
is narrow (about one in three hundred).

### 6.53 Thirty-four run segments of BitSet, compared with Java line by line (2026-10-27, 34 segments)

`testBitSet` 29 → 30 cases. The 29 cases this directory had were handwritten assertions (two of them are conclusions matched by a one-shot probe
in an earlier round), with no resident reference-value table. This batch puts the whole interface into a "run" and asks it: each segment is
"construct it + a string of operations and questions", and the answers line up segment by segment. The reference oracle is the local JDK 17 (`java.util.BitSet`,
probe `/home/xilong/tmp/jprobe/BS95.java` → `bs95.txt`).

```
n / n:cap            two ways to construct                s / c / f with nothing after, with a bit number, with from-to, with bit number=0/1
g:i                  one bit                  nsb / ncb / psb / pcb   four searches
len / card / size / empty                     toString / toByteArray (hexadecimal) / toLongArray (by words)
h                    hash                    and / or / xor / andnot / inter / eq  with another table built by bit number
```

**After the change, the 34 segments are the same one by one.** Two segments were red before the change (both the place in §5.39). Java facts pinned:

- `new BitSet()` has size 64, `new BitSet(0)` is 0, and `new BitSet(1)` is also 64 (a leftover counts as one word);
  after `set(64)` it is 128;
- `length()` is "the highest bit number + 1", and `size()` is "word count × 64" — so both are 64 for `{63}`,
  and `{64}` is 65 and 128;
- `toByteArray` writes the highest byte at the end (big-endian), `{63}` answers `0000000000000080`,
  and an empty set answers zero bytes; `toLongArray` goes only up to the highest non-zero word, and `{0,64}` answers `1,1`;
- `hashCode` starts at `1234`, then word by word `h ^= word * (i+1)`, and finally `(h>>32) ^ h` takes the low 32 bits;
  `{}` answers 1234, `{0}` answers 1235, `{0,1,2,63,64,130}` answers -2147482405, and `{0,64}` answers 1233;
- `previousSetBit(-1)` and `previousClearBit(-1)` answer -1 and **do not reject**, and only `nextSetBit(-1)` rejects;
- on an empty set, `nextClearBit(0)` answers 0 and `previousClearBit(0)` answers 0.

**Two pitfalls of the interpreter itself** (neither is a defect of the implementation): a writing of "a string of bit numbers" such as `s:0,2,4,6` has to be parsed on its own
(the first version fell into the "a single bit number" branch, `atoi("0,2,4,6")` gets 0, and the whole family was false red); "set all" in
Java is `set(0, size())`. This library has no `Set()` with no argument, so it has to be written following size.

### 6.54 Thirty run segments of PushbackInputStream, compared with Java line by line (2026-10-27, 30 segments)

`testPushbackInputStream` 22 → 23 cases. The existing 22 cases asked every question once (read, push back,
skip, available, mark, close, and the constructor's rejections). What this batch asks is **interleaving**: each segment is

```
<how many cells the pushback buffer has> | <the bytes in the stream underneath, hexadecimal separated by commas> | <a string of operations>
r read one      rb:n read n       u:hh push back one      uv:hh,hh push back a string
uo:hh,hh,hh:off:len push back a window      sk:n skip          av available     ms mark supported
mk:n mark      rs reset           cl close
```

The reference oracle is the local JDK 17 (`java.io.PushbackInputStream` over `ByteArrayInputStream`, probe
`/home/xilong/tmp/jprobe/PB96.java` → `pb96.txt`). Generator
`/home/xilong/tmp/append_pb96.py`, mutations `/home/xilong/tmp/mut_96.py` (all 5 groups red).

**The same on all 30 segments, one by one. No defect caught.** Java facts pinned:

- when the buffer has only one cell, pushing a second one back after pushing one is `IOException`, and **reading one off first** makes room again
  (the segment `r;u:7a;r;…` asks exactly this);
- after pushing a string back, the order read back agrees with the array; an **out-of-window** `unread(buf, off, len)` is
  `ArrayIndexOutOfBoundsException` (`off+len` past the array, a negative `off`, and a negative `len` all count),
  while a legal window that the buffer cannot hold is `IOException` — the two rejections belong to two places. Do not mix them;
- a read after close is `IOException`, and closing once more reports no error; a read on an empty stream answers -1, and `available` answers 0;
  `markSupported` answers false, `reset` answers `IOException`, and `mark` does nothing;
- the buffer size must be positive (`new PushbackInputStream(in, 0)` is `IllegalArgumentException`).

**Three pitfalls of the interpreter itself** (three rounds run for nothing; writing a "run" table of this kind meets all of them): the "head" of a line has to be split out on its own
(the first step is **after its second vertical bar**, or else the first step is swallowed into the bytes of the line head, and the whole line's answer is short one column);
a byte string on the Java side is hexadecimal separated by commas (`61,62,63`). Written as six characters in a row, `split(",")`
cuts out only one piece, and the whole stream holds one byte (the symptom is "one read and it is -1"); "the string pushed back" is likewise separated by commas,
and the two parsers have to agree.

### 6.55 Thirty read segments of DataInputStream, compared with Java line by line (2026-10-27, 30 segments)

`testDataStream` 29 → 30 cases. The existing 29 cases asked every write and every read on its own. What this batch asks is
**the moment of the read**: each segment is given a string of bytes, and then asked in order — "what happens when another read comes after one read" is exactly
where the end of a stream and malformed text show. The reference oracle is the local JDK 17 (`java.io.DataInputStream` over
`ByteArrayInputStream`, probe `/home/xilong/tmp/jprobe/DS97.java` → `ds97.txt`),
generator `/home/xilong/tmp/append_ds97.py`, mutations `/home/xilong/tmp/mut_97.py` (all 5 groups red).

```
b  readBoolean   bb  readByte   ub  readUnsignedByte   sh  readShort  us  readUnsignedShort
ch readChar      i   readInt    ll  readLong           f   readFloat  d   readDouble
utf readUTF      fl:n readFully(n)      sk:n skipBytes(n)      av available
```

**The same on all 30 segments, one by one. No defect caught.** Java facts pinned:

- the divide between signed and unsigned: `readByte(0xff) = -1` while `readUnsignedByte = 255`;
  `readShort(0x8000) = -32768` while `readUnsignedShort = 32768`;
- `readBoolean` looks only at "not zero" — `0x7f` is also true;
- a floating-point read comes back matching by bits: `3f800000` answers 1065353216, `7f800000` is infinity, and `7fc00000` is NaN;
- the four malformations of `readUTF` each have their own answer: `ff`, `c2` (only one of a two-byte sequence arrived), `c2 41`,
  and `ed a0 80` (one half of a surrogate pair) are all `UTFDataFormatException`, while **declaring three bytes and only two arriving**
  is `EOFException`; `e4 b8 ad` is 「中」, and `c2 a9` is "©"; a length of zero answers an empty string;
- `readFully(n)` with not enough bytes is `EOFException` (it is not "however many were read, that is the answer");
- `skipBytes` stops at the end, and what it answers is **the count actually skipped** (asking for 5 when there are only 3 answers 3). A negative answers 0;
- `available` decreases as it is read, and is 0 when the read is finished.

**Two pitfalls of the interpreter itself** (neither is a defect of the implementation): although `ReadFully(buffer, offset, size)`
is written `[out]` on the cdl, the implementation **fills the array the caller gives** (the same convention as Java), so the array has to be opened to the size
first; when assembling the answer, "the length of the string already assembled" cannot be used as "whether this is the first answer" —
**the first answer may itself be an empty string** (`readUTF` of a length of zero), and then one separator is missing, and the whole line looks like
one column short. Also: malformed text answers `como::io::E_UTF_DATA_FORMAT_EXCEPTION` in this library
(0x80010310), not the `E_ILLEGAL_ARGUMENT_EXCEPTION` I guessed at first.

### 6.56 Thirty run segments of BufferedInputStream, compared with Java line by line (2026-10-27, 30 segments)

`testBufferedInputStream` 17 → 18 cases. The existing 17 cases asked every handwritten surface. What this batch asks is
**the moment of "can the mark still be used"** — Java accepts it only when "the mark still stands on the bytes that are in the buffer",
and that line moves as bytes are read past it. A single assertion cannot ask it. The reference oracle is the local JDK 17
(`java.io.BufferedInputStream` over `ByteArrayInputStream`, probe
`/home/xilong/tmp/jprobe/BI98.java` → `bi98.txt`), generator
`/home/xilong/tmp/append_bi98.py`, mutations `/home/xilong/tmp/mut_98.py` (all 6 groups red).

```
r read one      rb:n read n       sk:n skip        av available
ms mark supported   mk:n mark          rs reset          cl close
```

**The same on all 30 segments, one by one. No defect caught.** Java facts pinned:

- what the limit limits is **"how much has been read after the mark"**: `mark(2)`, read two, and `reset` is allowed
  (`mk:2;r;r;rs;r;r` answers 97,98,97,98). `mark(1)` and reading two is not allowed (`!IOException`);
- **the same readlimit, a different buffer size, a different answer**: with a buffer of 2 cells, `mark(9)` and reading four in a row, the
  mark has already been pushed out (`rs` answers IOException). With a buffer of 8 cells, the same reads can still `reset`
  (answers 97,98,99,100,-,97);
- `reset` with no mark is IOException, and **`reset` after close is too**;
- a read after close is IOException, and closing once more reports no error; when the read is finished, `available` is 0;
- `skip` of a negative answers 0, and it stops at the end (asking for 5 when there are only 3 answers 3); `markSupported` answers true.

**One distinction of the writing from the previous batch (not a defect)**: the initial value of `firstAnswer` in this batch is `false`,
because the answer of the "construct it" step has already been written into the string, so there should be a separator before the first **step**;
the PushbackInputStream batch writes the head first and then enters the loop, so the flag has to start at `true`. The difference between the two is only
"whether the head already counts as one answer". Do not copy the initial value. **Never decide the separator by "whether the string length is zero"**
— when `readUTF` reads a length of zero, the first answer is an empty string, and that way one separator is missing (the previous batch stepped on this).

### 6.57 Twenty-five write segments of BufferedOutputStream, compared with Java line by line (2026-10-27, 25 segments)

`testBufferedOutputStream` 14 → 16 cases. The existing 14 cases each ask one surface. What this batch asks is **which layer a write lands on**:
each segment is given the number of buffer cells, then writes, `flush`, and close in order, and after every step looks at what the stream underneath already holds.
The reference oracle is the local JDK 17 (`java.io.BufferedOutputStream` over `ByteArrayOutputStream`). The probe has been taken into the repository:
`test/libcore/probes/io/bufferedoutputstream/BO99.java` → `bo99.txt`.

```
b:hh write one byte      w:hh,hh write a string      f flush      c close
n    what the stream underneath holds now (answered as "how many:hexadecimal")
```

**The same on all 25 segments, one by one** (another 3 segments did not enter the table; see §8 item 13). Java facts pinned:

- a one-cell buffer: when three bytes are written, each one first pushes the previous one out;
- **a block exactly equal to the buffer size passes straight through the buffer** (`8|` writes eight, `2|` writes three, and the layer underneath gets all of it at once),
  while a block "one short" still enters the buffer first;
- writing 0 bytes moves nothing; `flush` done twice in a row answers the same; close pushes out what has been accumulated;
- a buffer cell count that is not positive cannot be constructed (`IllegalArgumentException`);
- `0xff` and `0x80` land as the bytes themselves (no sign handling).

All 6 mutation groups turned red (`/home/xilong/tmp/mut_99.py`): the buffer cell count is not checked for sign, the boundary of a single-byte write
uses `>`, a block of exactly one buffer is not passed straight through, `FlushBuffer` does nothing, `Flush` does not push first, and `Close` does not flush first.

### 6.58 The whole static surface of Integer, compared with Java line by line (2026-10-27, 24 values + 33 texts)

`testInteger` 27 → 28 cases. The existing 27 cases each ask one surface (some had already been matched against the JDK for a few lines), but there was no table that asks
"one value across the whole static surface". This batch asks two families. The reference oracle is the local JDK 17
(the probe has been taken into the repository: `test/libcore/probes/core/integer/IN100.java` → `in100.txt`).

```
24 values × 26 columns   decimal / binary / octal / hexadecimal   read as unsigned (decimal, hexadecimal, toUnsignedLong)
                  bitCount / highestOneBit / lowestOneBit / leading zeros / trailing zeros / signum
                  reverse / reverseBytes / rotateLeft(4) / rotateRight(4) / compare with zero / hashCode
                  the four narrowings of the box, byte / short / int / long, the box hash, the float / double bits of the box
33 texts × 2 columns  parseInt(text) and parseInt(text, radix)
```

**The same on all 57 lines, one by one. No defect caught.** Java facts pinned:

- all four writings of a negative come by bits (the hexadecimal of -1 is `ffffffff`), and the unsigned reading is `4294967295`;
- `highestOneBit(0)` and `lowestOneBit(0)` both answer 0, and `numberOfLeadingZeros(0)` answers 32;
- `rotateLeft(v,4)` and `rotateRight(v,4)` are inverses of each other (`-2` rotated either way answers 2147483647 and -17),
  while `reverse` and `reverseBytes` have nothing to do with each other (`-2` answers 2147483647 and -16777217);
- `parseInt(" 1")` and `parseInt("1 ")` are both `NumberFormatException` (stripping whitespace is the caller's business),
  `parseInt("0x10")` is rejected in decimal, and `parseInt("0x10", 16)` is rejected the same way (`x` is not a digit);
- `parseInt("zzzzzz", 36)` answers 2176782335; `parseInt("7fffffff", 16)` answers 2147483647.

All 7 mutation groups turned red (`/home/xilong/tmp/mut_100.py`).

### 6.59 The whole static surface of Long, compared with Java line by line (2026-10-27, 24 values + 10 pairs + 33 texts)

`testLong` 22 → 23 cases. The same shape as the previous batch (Integer), but the 64-bit side has three things that are actually worth something:
**unsigned compare, unsigned divide, and unsigned remainder** — the same string of bits has to be read in Java as "a number twice as big". The reference oracle is
the local JDK 17 (the probe has been taken into the repository: `test/libcore/probes/core/long/LN101.java` → `ln101.txt`).

```
24 values × 26 columns   four writings / two unsigned writings / bitCount / highestOneBit / lowestOneBit /
                  leading zeros / trailing zeros / signum / reverse / reverseBytes / rotate either way / compare with zero /
                  hashCode / the four narrowings of the box / the box hash / the float and double bits of the box
10 pairs × 3 columns    compareUnsigned / divideUnsigned / remainderUnsigned (including a divisor of zero)
33 texts × 4 columns  parseLong and parseUnsignedLong, each with and without a radix
```

**The same on all 67 lines, one by one. No defect caught.** Java facts pinned:

- `parseUnsignedLong("18446744073709551615")` answers **-1** (those 64 ones are read as a signed value),
  `parseUnsignedLong("9223372036854775808")` answers `MIN_VALUE`, and `parseLong` is
  `NumberFormatException` for both;
- `parseUnsignedLong("-1")` rejects — an unsigned reading does not accept a minus sign;
- `divideUnsigned(-1, 2)` answers 9223372036854775807, `remainderUnsigned(-1, 2)` answers 1,
  completely different from the signed `-1/2 = 0` and `-1%2 = -1`; `compareUnsigned(-1, 2)` answers 1
  (a negative is the largest number here), and a signed compare gives -1;
- when the divisor is zero, both `divideUnsigned` and `remainderUnsigned` answer **`ArithmeticException`**
  (measured on the reference-value table; **the message of the previous commit `76bab319` wrote these two exception names the wrong way around. Go by this section**).

All 7 mutation groups turned red (`/home/xilong/tmp/mut_101.py`): unsigned divide, remainder, and compare each fall back to signed,
the bit count is short, a left rotate drops the high bits, `reverse` does nothing, and the unsigned writing carries a sign.

### 6.60 The whole static surface of Short, compared with Java line by line (2026-10-27, 24 values + 33 texts)

`testShort` 16 → 17 cases, and §5.40 was fixed. The reference oracle is the local JDK 17 (the probe has been taken into the repository:
`test/libcore/probes/core/short/SH102.java` → `sh102.txt`).

```
24 values × 14 columns   decimal / hexadecimal / toUnsignedInt / toUnsignedLong / reverseBytes /
                  compare / hashCode / the four narrowings of the box, byte, short, int, long /
                  the box hash / the float and double bits of the box
33 texts × 2 columns  parseShort(text) and parseShort(text, radix)
```

**After the change, the 57 lines are the same one by one.** Java facts pinned:

- `Short.compare(2, 0)` answers **2**, and `Short.compare(-32768, 0)` answers **-32768** (the difference, not the sign);
- `toUnsignedInt((short)-1)` answers 65535, and `toUnsignedLong` the same, while `hashCode` answers -1;
- `reverseBytes((short)0x1234)` answers 13330 (that is `0x3412`);
- `parseShort("65535")` and `parseShort("65535", 10)` are both `NumberFormatException`
  — the radix does not change the width. If it does not fit, it does not fit;
- `32768` and `-32769` are rejected as out of range, and `" 1"` and `"1 "` are rejected too;
- `byteValue` of a box truncates to the low eight bits (`(byte)0xffff` answers -1). It does not saturate.

All 5 mutation groups turned red; **one group is an equivalent mutation**: `static_cast<Byte>(mValue & 0xff)` and
`static_cast<Byte>(mValue)` are the same value, because a cast to Byte already truncates to the low eight bits, and that mask is a no-op.

### 6.61 The whole static surface of Byte, compared with Java line by line (2026-10-27, 24 values + 33 texts)

`testByte` 17 → 18 cases, and §5.41 was fixed. The reference oracle is the local JDK 17 (the probe has been taken into the repository:
`test/libcore/probes/core/byte/BY103.java` → `by103.txt`).

```
24 values × 12 columns   decimal / toUnsignedInt / toUnsignedLong / compare / hashCode /
                  the four narrowings of the box, byte, short, int, long / the box hash / the float and double bits of the box
33 texts × 2 columns  parseByte(text) and parseByte(text, radix)
```

**After the change, the 57 lines are the same one by one.** Java facts pinned:

- `toUnsignedInt((byte)-1)` answers 255, and `toUnsignedLong` the same, while `hashCode` answers -1;
- `Byte.compare(-128, 0)` answers **-128** (the difference, not the sign);
- `parseByte("255")` and `parseByte("255", 10)` are both `NumberFormatException` —
  the radix does not change the width;
- `128` and `-129` are rejected as out of range, and `" 1"` and `"1 "` are rejected too; `"+127"` is accepted;
- `byteValue` of a box is the original value (the eight-bit kind), and `shortValue`/`intValue`/`longValue`
  all extend by sign.

All 4 mutation groups turned red (`/home/xilong/tmp/mut_103.py`).

### 6.62 The whole static surface of Character, compared with Java line by line (2026-10-27, 28 characters + 12 digits)

`testCharacter` 15 → 16 cases. The reference oracle is the local JDK 17 (the probe has been taken into the repository:
`test/libcore/probes/core/character/CH104.java` → `ch104.txt`).

```
28 characters × 27 columns  code point / compare / hashCode / digit at three radices / getNumericValue / getType /
                  toLowerCase, toUpperCase, toTitleCase /
                  sixteen isXxx (Alphabetic, Defined, Digit, Ideographic,
                  IdentifierIgnorable, ISOControl, Letter, LetterOrDigit, LowerCase,
                  Mirrored, SpaceChar, TitleCase, UnicodeIdentifierStart, Part,
                  UpperCase, Whitespace) / four hexadecimal digits
12 forDigit    including digit equal to the radix, greater than the radix, radix 1/37, digit -1
```

**The same on all 40 lines, one by one. No defect caught.** Java facts pinned:

- `Character.compare` answers **the difference** (`x - y`), the same writing as Short and Byte;
- `digit('A', 10)` answers -1 while `digit('A', 16)` answers 10 — the radix decides whether a letter counts as a digit;
- `getNumericValue('中')` answers -1, and `getType('中')` answers 5 (OTHER_LETTER);
- a fullwidth letter (`ff21` / `ff41`) has nothing to do with the halfwidth one. Each converts into its own half;
- `forDigit` answers `'\u0000'` when the digit is not less than the radix, or the radix is not in 2..36.

**One "cannot be asked", recorded as it is**: the code-point family (`isValidCodePoint` / `isBmpCodePoint` /
`isSupplementaryCodePoint`) has a different contract on the two sides — Java takes `int`, and this side takes `Char` (sixteen bits).
So those three questions can ask only within sixteen bits here, and do not line up with things like Java's `isValidCodePoint(0x110000)`.
This batch **does not ask the whole family**, rather than forcing two different questions into one line.

All 6 mutation groups turned red (`/home/xilong/tmp/mut_104.py`). **One group is an equivalent mutation**: moving the out-of-range judgment of `forDigit`
to the caller, written as "out of range answers 0", is the same value as Java itself answering `'\u0000'` for out of range —
that judgment is inside `ForDigit` already.

### 6.63 The ones in Math that the specification makes exact, compared with Java line by line (2026-10-27, 22 + 11 + 5 lines)

`testMath` 20 → 21 cases. This batch **deliberately does not ask** the ones handed to the machine library to resolve (`sin` / `cos` / `exp` /
`log` / `pow` / `cbrt` / `hypot` / `sinh` …): their last bit is decided by the local libm, and a difference of one bit is not this
library's fault. Only what the language has pinned is asked:

```
22 numbers × 12 columns   abs / the float bits of the box / ceil / floor / rint / round to long /
                  signum / ulp / nextUp / nextDown / getExponent / sqrt
11 integers × 12 columns  abs, max, min; floorDiv and floorMod each against 4, -4, 0 (0 wants
                  ArithmeticException); abs / floorDiv / floorMod of the same batch on long
5 pairs × 2 columns       IEEEremainder(x, 3.0) and copySign(x, -1.0)
```

The reference oracle is the local JDK 17 (the probe has been taken into the repository: `test/libcore/probes/core/math/MA105.java` →
`ma105.txt`).

**The same on all 43 lines, one by one. No defect caught.** Java facts pinned:

- `abs(Integer.MIN_VALUE)` is still `MIN_VALUE` (overflow is defined, not an error);
- `floorDiv(1, -4)` answers -1 while `floorMod(1, -4)` answers -3 — the remainder of rounding toward negative infinity **follows the divisor**;
- `round(1.5)` answers 2, and `round(-1.5)` answers -1 — it is `floor(x + 0.5)`, not "round half up";
- `rint(2.5)` answers 2 — banker's rounding;
- `sqrt(-3.0)` answers NaN, `ulp(0.0)` answers `4.9e-324`, and `nextUp(-0.0)` answers `Double.MIN_VALUE`;
- when the divisor is 0, both `floorDiv` and `floorMod` are `ArithmeticException`.

All 6 mutation groups turned red (`/home/xilong/tmp/mut_105.py`): ceil replaced by floor, ulp replaced by a constant,
nextUp replaced by nextDown, the exponent +1, floorMod replaced by `%`, and floorDiv replaced by `/`.

### 6.64 Twenty-four run segments of ByteArrayOutputStream, compared with Java line by line (2026-10-27, 24 segments)

`testByteArrayOutputStream` 14 → 15 cases. The questions of this kind are all about "the hand-off", so what is asked is a run:
each segment is given a starting capacity, then writes, resets, **takes a snapshot**, and hands the contents to another stream, in order. The reference oracle is the local
JDK 17 (the probe has been taken into the repository: `test/libcore/probes/io/bytearrayoutputstream/BA106.java` →
`ba106.txt`).

```
b:hh write one byte   w:hh,hh write a string   w:hh,hh,hh:off:len write a window
n length and contents (hexadecimal)            t toString()       r reset
s take a snapshot          p reread the snapshot        o hand to another stream (look at that stream's length and contents)
c close            f flush
```

**The same on all 24 segments, one by one. No defect caught.** Java facts pinned:

- what `toByteArray` hands over is **a copy**: write again after taking a snapshot, and read the snapshot again, and the snapshot is still the contents of the moment it was taken;
- reset only puts the length back to zero, and **does not touch the copy already handed over**;
- a starting capacity of 0 can still accumulate; a negative capacity is rejected at construction (`IllegalArgumentException`),
  and every later step is asked on "there is nothing";
- writing an out-of-bounds window is `IndexOutOfBoundsException`, while `off + len` exactly equal to the length is legal;
- neither `close` nor `flush` changes the contents already accumulated (after close it can still be written, and still be read);
- `writeTo` **appends** the current contents onto the target stream — two `writeTo` in a row, and the target stream holds two copies.

**One family did not enter the table, stated as it is**: the three lines of `toString(charset)` with a charset name were taken out —
`StringUtils::ToString` is still a stub on this side, and answers `E_UNSUPPORTED_OPERATION_EXCEPTION`.
The existing `ToStringDecodesTheCollectedBytes` in the directory already says "not implemented yet" in its comment.
One more line (write one 0x00 byte and then `toString()`) was also taken out: Java's answer contains a real NUL,
and writing it into a C++ string literal would turn the source file into binary.

All 6 mutation groups turned red (`/home/xilong/tmp/mut_106.py`).

**One record that was corrected**: the message of the commit of this batch's test (`dc284d36`) contains the sentence
"on this side `s=与`StringUtils::ToString` is still a stub". The three characters `s=与` are a typo. It should be
"on this side `StringUtils::ToString` is still a stub". Go by this section.

### 6.65 Twenty-eight lines of reference values for MathContext (2026-10-27)

`testMathContext` 16 → 17 cases, and §5.42 was fixed. The reference oracle is the local JDK 17 (the probe has been taken into the repository:
`test/libcore/probes/math/mathcontext/MC107.java` → `mc107.txt`).

```
7 lines   precision only: p:0, p:1, p:9, p:34, p:100, p:-1, p:-100
14 lines  precision with a mode: q:9:0 … q:9:7 (one for each of the eight modes), q:0:0, q:5:3 …
7 lines   text: the three correct ones, plus "9", "+9", " 9 ", "9 HALF_UP", "precision=9",
       "precision=9 roundingMode=FOO", lowercase half_up
four columns per line  precision / mode ordinal / toString / whether it equals another one rebuilt to the same specification
```

**After the change, the 28 lines are the same one by one.** Java facts pinned:

- a precision of 0 is legal (`UNLIMITED`), and a negative precision is rejected at construction (`IllegalArgumentException`);
- the text form **accepts only** `precision=N roundingMode=X`: `"9"`, `"+9"`, `" 9 "`, `"9 HALF_UP"`,
  `"precision=9"`, and lowercase `half_up` are all `IllegalArgumentException`;
- when only a precision is given, the mode defaults to `HALF_UP` (so the `toString` of `p:9` and of `q:9:4` is the same one);
- what a mode writes in `toString` is the enumeration's **name**, not the ordinal (see §5.42).

All 6 mutation groups turned red (`/home/xilong/tmp/mut_107.py`): the mode is printed back as a number, `UNNECESSARY` is printed as
`HALF_EVEN`, the precision is one short, a negative precision is let through, `Equals` is always true, and a text that gives only a precision is also accepted.

### 6.66 Twenty-five run segments of ByteArrayInputStream, compared with Java line by line (2026-10-27, 25 segments)

`testByteArrayInputStream` 13 → 15 cases. The same shape as the BufferedInputStream batch. What is asked is a run: each segment is given
bytes and a window, then read, mark, reset, skip, and close, in order. The reference oracle is the local JDK 17 (the probe has been taken into the repository:
`test/libcore/probes/io/bytearrayinputstream/BAI108.java` → `bai108.txt`).

```
<bytes>|<start>:<length>|<steps>      r read one   rb:n read n   sk:n skip
                                av available    mk:n mark       rs reset   c close
```

**The same on all 25 segments, one by one.** Java facts pinned:

- a mark on this kind **never expires**: however far it is read after the mark, it can still reset (the bytes were all in hand to begin with),
  **the opposite** of BufferedInputStream, where "it expires by how much has been read past it";
- **`reset` with no mark is not an error**: at construction the mark already equals the start, so `rs;r` reads the first byte;
  `rs` again after reading to the end still lands on the start;
- a window **that sticks out past the bytes reports no error, and is only truncated**: open `0:9` on four bytes, and after reading one, `available` is 3;
- a window that lands exactly at the end (`4:0`) answers -1 on a read, and `available` answers 0;
- `skip` stops at the end and answers the count actually skipped. A negative answers 0;
- **after close it can still be read, and `available` can still be asked** (this kind has no such thing as "closed"), and closing once more reports no error either;
- on an empty array, a read is -1, `available` is 0, and `skip` answers 0.

All 6 mutation groups turned red (`/home/xilong/tmp/mut_108.py`): `available` does not count what has been read, reset walks one cell too far,
the mark is recorded one cell late, `skip` goes past the end, the window is not truncated, and a read goes past the end.

**One deviation, recorded only, not changed** (§8 item 17): when a window **starts before the bytes** (`-1:2`), Java looks at
nothing at construction, and the first read is what walks in front of the array and throws `ArrayIndexOutOfBoundsException`; this library rejects it at construction.
That line therefore did not enter the table, and another case, `AWindowBeforeTheBytesIsRefusedAtOnceHere`, pins this library's choice.

### 6.67 Twenty-three run segments of StringReader, compared with Java line by line (2026-10-27, 23 segments)

`testReader` 13 → 14 cases, and §5.43 was fixed. This directory used to have only four cases asking StringReader, each one surface;
this batch asks a run. The reference oracle is the local JDK 17 (the probe has been taken into the repository:
`test/libcore/probes/io/stringreader/SR109.java` → `sr109.txt`).

```
<character numbers, separated by commas>|<steps>   r read one   rb:n read n   sk:n skip
                               rd ready     mk:n mark       rs reset    c close
```

**After the change, the 23 segments are the same one by one.** Java facts pinned:

- a mark **never expires** (the characters are all in hand), and `reset` with no mark lands on the first character; `reset` again after reading to the end
  still goes back to the start, and `read` answers -1 again;
- **`ready` always answers true during a normal read** — the characters are all in hand, and there is nothing to wait for;
- `skip` stops at the end and answers the count actually skipped. A negative answers 0; a read on an empty string is -1, and `ready` still answers true;
- after close, `read`, `ready`, `reset`, `mark`, and `skip` are **IOException in every case**, and closing once more reports no error;
- `mark(-1)` is `IllegalArgumentException`, while `mark(9)` (a limit larger than what is left) is accepted anyway —
  the limit means nothing on this class. The only thing to enforce is "a negative is not a limit".

All 4 mutation groups turned red (`/home/xilong/tmp/mut_109.py`): still "ready" after close, still resets,
a negative limit is accepted anyway, and `skip` goes past the end.

### 6.68 Seventeen run segments of BufferedWriter, compared with Java line by line (2026-10-27, 17 segments)

`testBufferedWriter` 13 → 14 cases. The previous batch (§5.43) hit, on `StringReader`, "three doors still open after close".
This batch follows that line and checks the write side of the same family — and it turns out to be checked thoroughly: `EnsureOpen()` is called on
`Write`, `FlushBuffer`, `Flush`, and `Close`. After close, a write, `newLine`, and `flush`
are `IOException` in every case, the same as Java.

The reference oracle is the local JDK 17 (the probe has been taken into the repository:
`test/libcore/probes/io/bufferedwriter/BW110.java` → `bw110.txt`).

```
<buffer cells>|<steps>   c:hh write one character   s:hh,hh write a string   w:hh,hh:off:len write a window
                   n what the layer underneath holds now (answered as "how many:number,…")  nl new line   f flush   cl close
```

**The same on all 17 segments, one by one.** Java facts pinned:

- a write that fits **waits in the buffer** (after writing one, the layer underneath still holds 0 characters), and is pushed down only when full;
- when a block is **not smaller than the buffer**, it is pushed empty first and then written straight through — so a one-cell buffer's `1|` reaches the layer underneath on every character;
- `newLine()` goes through the same buffer (two newlines also wait first in an eight-cell buffer);
- close pushes down what has been accumulated; after that, both a write and `flush` are `IOException`, **while reading the layer underneath is still allowed**
  (the layer underneath is another stream, and what was closed is this buffer layer);
- a buffer cell count that is not positive cannot be constructed (`IllegalArgumentException`), and every later step is asked on "there is nothing".

**Three lines did not enter the table, each for its own reason**:

1. the two out-of-window lines differ only in the exception's **name** — Java is `StringIndexOutOfBoundsException`, and this library has only one
   `IndexOutOfBoundsException` for arrays and for text (the family of §8 item 8);
2. the `append` lines did not enter the table: this batch takes the three "write" paths, and the character-sequence one is left for the `Writer` batch.

All 3 mutation groups turned red (`/home/xilong/tmp/mut_110.py`): `EnsureOpen` always true, `FlushBuffer` does not push
down, and `newLine` writes nothing.

### 6.69 Twenty run segments of StringWriter, compared with Java line by line (2026-10-27, 20 segments)

`testStringWriter` 9 → 10 cases. The reference oracle is the local JDK 17 (the probe has been taken into the repository:
`test/libcore/probes/io/stringwriter/SW111.java` → `sw111.txt`).

```
c:hh write one character   s:hh,hh write a string   s:hh,hh:off:len write a window
a:hh,hh append a string  a:hh,hh:s:e append a window   ac:hh append one character   an append null
n what has been accumulated now (answered as "how many:number,…")   f flush   cl close
```

**The same on all 20 segments, one by one. No defect caught.** Java facts pinned:

- the three write paths and the three append paths **land in the same buffer**, and the order is the order they came in;
- what `append(null)` lands is the four letters `null` (it is not "land nothing");
- **`close()` does nothing — writing continues after close**; `flush()` is also a no-op (there is no downstream).
  This is the opposite of the BufferedWriter of §6.68 (there, a write after close is `IOException`);
- an out-of-window is `StringIndexOutOfBoundsException` — this library has a dedicated code
  `E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION`. At first I matched it against the general `E_INDEX_OUT_OF_BOUNDS_EXCEPTION`,
  and wrongly took it as only a different name.

**This batch was stuck once by a probe of my own, and it is worth recording.** The first version wrote the `n` step as `said[i]`,
so 「中文」 was read back as `-28,-72` (those are the first two UTF-8 bytes of 「中」). I once thought the writer had
broken non-ASCII, and stopped this batch. A minimal reproduction (a temporary gtest) gave:

```
String s = 中 文      GetLength()=2   GetChar(0)=20013  GetChar(1)=25991
                      s[0]=-28        s[1]=-72
```

**`GetLength()` of `String` counts characters, while `operator[]` indexes UTF-8 bytes** — the two
happen to agree only on pure ASCII text. After changing it to `GetChar(i)`, all 20 segments are green, and the writer itself has no problem.
**Any table that looks at a `String` character by character must use `GetChar`; every table before this was ASCII, and this was never stepped on.**

All 3 mutation groups turned red (`/home/xilong/tmp/mut_111.py`): close answers failure, what is read out is always an empty string,
and the text written in is truncated to half.

### 6.70 Fifteen run segments of FileInputStream, compared with Java line by line (2026-10-27, 15 segments)

`testFileInputStream` 10 → 12 cases. The reference oracle is the local JDK 17 (the probe has been taken into the repository:
`test/libcore/probes/io/fileinputstream/FI112.java` → `fi112.txt`). Each segment first writes the bytes into a file under `/tmp`,
then opens a stream and reads them back — so these lines are staked on both ends, "written in" and "read out".

**The same on all 15 segments, one by one.** Java facts pinned: a read at the end answers -1 while `available` answers 0; on an empty file the two are the same;
`skip` stops at the end and answers the count actually skipped; **after close, both a read and asking `available` are `IOException`, and closing once more
reports no error**; `0xff` and `0x80` are read out as 0..255 (no sign extension).

2 mutation groups: still able to read after close → red; still able to ask `available` after close → **green (equivalent)** — on close
the file descriptor is released along with it, and `available(fd)` fails on its own. Removing that check shows no difference.

### 6.71 Fourteen run segments of FileOutputStream, compared with Java line by line (2026-10-27, 14 segments)

`testFileOutputStream` 14 → 15 cases. Each segment is given "append or start over" and the bytes already in the file, then writes,
`flush`, and close; `n` reads the file back **from outside the stream** — so these lines look at the bytes that really landed on the file,
not at what the stream thinks it wrote. The reference oracle is the local JDK 17 (the probe has been taken into the repository:
`test/libcore/probes/io/fileoutputstream/FO113.java` → `fo113.txt`).

**The same on all 14 segments, one by one.** Java facts pinned:

- a stream that does not append **empties the file as soon as it is opened** (the file had `abc`, one byte is written, and only that one byte is left in the file);
- an appending stream writes on after what is there (`abc` + `d` gives `abcd`);
- two writes in a row in one stream write on, and do not overwrite; an empty write (0 bytes) does not change the file;
- a write after close is `IOException`, and closing once more reports no error; `0xff`, `0x80`, and `0x00` land as they are.

**Mutation check (done later, 2026-10-27)**: two groups turned red, and three groups were confirmed to be equivalent mutations.

- red: `Write(buffer, offset, size)` writes one byte short; a single-byte write is off by one (`buf[0] = byte + 1`);
- green (equivalent): remove the check `if (closed && size > 0)` — the lower `IoBridge::Write`, once the descriptor
  has been released, fails on its own, and throws the same `E_IO_EXCEPTION`. **No difference can be seen from outside**;
- green (equivalent): narrow that check to `size > 1` — the same as above, and an empty write does not land to begin with;
- green: hard-wire `mAppend = false` — this overload is not the one the test walks (`New(name, append, …)`
  walks another constructor).

So this batch is of the same grade as the other batches; the "mutations still to be filled in" recorded earlier is closed here.

### 6.72 Directories not in a table yet, and the price each one has to pay (2026-10-27)

Up through this batch, under `test/libcore/como`, every directory that has a Java counterpart and can take the local JDK as reference values
basically already has a table. What is left either has no Java counterpart, or has one, but at a different price. This list is for the person who
picks it up next time, and **every item writes "where the pitfall is"**, because it has been stepped on.

**No Java counterpart (there will never be a table; do not look again)**: `util/stdvector`(51), `util/stdstring`(33),
`util/dataview`(49), `core/stringutils`(15), `security/cca`(22, specific to the structure), and the ones in `util/concurrent/*`
that go by threads (time-related, not "the same input, the same output").

**Has a counterpart, but the reference oracle has to be settled first**:

- `util/calendar`(37) and `util/gregoriancalendar`(20): the answers of `Calendar` depend on the default time zone,
  and §8.5 has already recorded two calendar cases that depend on the machine's default time zone. To fit a table, **pin the time zone first** (on the Java side
  `Calendar.getInstance(TimeZone.getTimeZone("GMT"))`, and on this library's side `TimeZone::SetDefaultID`),
  or else another machine goes red;
- `text/simpledateformat`(24), `util/formatter`(18), `util/locale`(21), `util/regex`(48):
  all go through ICU, and the answers change with the ICU version. To use them, first confirm that the local ICU agrees with that Android copy, or else a red table
  does not mean a defect;
- `io/outputstreamwriter`(14): charsets, the same as above;
- `io/directbytebuffer`(16): `CDirectByteBuffer::New(cap, address, fd, isReadOnly, …)`
  **wants a raw address**. The test has to mmap a block itself and hand it in. It can be done, but it is not an amount done "in passing". A batch of its own;
- `math/bigdecimal`(49) and `math/biginteger`(69): Java tables already exist (9 places each, several tables), but **the method surface
  is far from fully asked** (the eleven roundings of `setScale`/`divide`, `toPlainString`/`toEngineeringString`,
  `movePointXxx`, and the boundaries of `pow`). The next richest piece of ground is right here.

**Three lessons left for whoever comes later** (all stepped on in this round):

1. any table that looks at a `String` character by character **uses `GetChar(i)`**, and does not use `s[i]` — the latter is a UTF-8 byte
   (§6.69);
2. before a mutation of the "boundary check" kind, **first make a mutation that is bound to be observable** (for example, write one byte short) to confirm the table has teeth,
   or else "the table does not bite" cannot be told apart from "the layer underneath already has a fallback" (the later-done stretch of §6.71);
3. before running the full suite, **export `RPC_OVER_ZeroMQ_SUPPORT_Enable=enable`**, or else a cmake reconfigure quietly drops ZeroMQ
   and nine RPC binaries are false red; `bug_hunting/zeromq` occasionally jitters on an event count, and a single rerun is enough to recheck.

### 6.73 The rounding family and the writing family of BigDecimal (2026-10-27, 71 lines)

`testBigDecimal` 49 → 50 cases. §6.72 listed this piece as "the richest piece of ground". This batch took in the most urgent half first:
**rounding** and **writing**. The reference oracle is the local JDK 17 (the probe has been taken into the repository:
`test/libcore/probes/math/bigdecimal/BD116.java` → `bd116.txt`).

```
27 lines  setScale: `<value>|<scale>|<mode>`, and each line is asked twice — with a mode and without a mode
10 lines  divide without a scale: `<a>|<b>`
12 lines  divide with a scale: `<a>|<b>|<scale>|<mode>`
15 lines  three writings: toPlainString / toEngineeringString / toString
 6 lines  movePointLeft and movePointRight (including a negative number of places)
```

**The same on all 71 lines, one by one. No defect caught.** Java facts pinned:

- **the two questions of setScale are not one question**: with no mode it is `UNNECESSARY` — dropping a digit is
  `ArithmeticException`, and it answers only when no digit is dropped. The line `1|0|7` is answered by both questions, while the two questions of `1.005`
  one answers and one rejects;
- keeping scale 2 of `1E+10` is `10000000000.00` (precision 13), and keeping scale -2 of `0.000` is `0E+2`
  — **a negative scale is written as an exponent in toString**;
- `divide` without a scale answers only when it **divides evenly**. `2.5/0.5` answers `5` (not `5.0`); `1/0` is
  `ArithmeticException` (not something else);
- `1/3` with scale 5: UP/CEILING/HALF_UP answer `0.33334`, and DOWN/FLOOR/HALF_DOWN/HALF_EVEN
  answer `0.33333`;
- `toPlainString` and `toString` part ways on a negative scale and on a large number: for `1E+10` the former is `10000000000`
  and the latter is `1E+10`; the exponent of `toEngineeringString` is **a multiple of 3** (`1E+10` → `10E+9`).

All 4 mutation groups turned red (`/home/xilong/tmp/mut_116.py`).

**The other half not asked yet** (left for the next batch): `stripTrailingZeros`, `scaleByPowerOfTen`, the
boundaries of `pow` (0^0, a negative exponent, MathContext), the signs of `divideToIntegralValue` and `remainder`,
the five rejections of `xxxValueExact`, `ulp`, and `round(MathContext)`.

### 6.74 Powers, exact narrowing, exact division, and remainder of BigDecimal (2026-10-27, 58 lines)

`testBigDecimal` 50 → 52 cases, continuing the list at the end of §6.73 and taking this piece in. The reference oracle is the local JDK 17
(the probe has been taken into the repository: `test/libcore/probes/math/bigdecimal/BD117.java` → `bd117.txt`).

```
14 lines  pow: 0..10, a negative base, 0^0, 0^-1, 2^-1, a fractional base, 1^100, 0.1^2
16 lines  four exact narrowings: each line asks byte / short / int / long at the same time
10 lines  divideToIntegralValue and remainder: ±7 against ±2, 7.5/2, 1/0.3, 0/5, a 20-digit number/7
 8 lines  stripTrailingZeros (including 1E+3, 0.10, 123.4500)
 5 lines  scaleByPowerOfTen (positive and negative exponents)
 7 lines  ulp
```

**The same on all 57 lines, one by one.** Java facts pinned:

- **exact narrowing is two things, "integral and it fits"**: of `1.5` and `1.0`, only the latter is accepted; all four questions of `1E+2` answer
  `100`; `128` is rejected by byte and accepted by short/int/long; all four questions of `0.00` answer `0`;
- a negative exponent of `pow` is `ArithmeticException` in every case (it is not "take the reciprocal"); `0^0` answers 1, `0^3` answers 0,
  and `0^-1` and `2^-1` are rejected;
- **the sign of `remainder` follows the dividend**: `-7` remainder `2` answers `-1`, `7` remainder `-2` answers `1`,
  and `7.5` remainder `2` answers `1.5`;
- **`divideToIntegralValue` truncates toward zero** (`-7/2` answers `-3`, not -4) — different from `floorDiv`,
  and this is the line most easily written wrong by following "round toward negative infinity";
- `ulp` is `10^-scale`: `1` answers 1, `1.0` answers 0.1, `1E+5` answers 1E+5, and `0.001` answers 0.001.

All 4 mutation groups turned red (`/home/xilong/tmp/mut_117.py`).

**One deviation, recorded only, not changed** (§8 item 19): `stripTrailingZeros()` of zero.

### 6.75 Eighteen run segments of GregorianCalendar, compared with Java line by line (2026-10-27, 18 segments)

`testGregorianCalendar` 20 → 21 cases. §6.72 listed the calendar piece as "the time zone has to be pinned first". This batch
pins the time zone and then asks: the reference oracle goes through `new GregorianCalendar(TimeZone.getTimeZone("GMT"))`, and this library goes through
`CSimpleTimeZone::New(0, "UTC", …)` and then builds the calendar — **neither side looks at the machine's default time zone**, so this table
is the same on another machine. The reference oracle is the local JDK 17 (the probe has been taken into the repository:
`test/libcore/probes/util/gregoriancalendar/GC118.java` → `gc118.txt`).

```
t:<millis> set the instant     l:0|1 strict or lenient    c clear
s:<field>:<value> set      a:<field>:<n> add       r:<field>:<n> roll
m read the instant             f read ten fields (year month day hour minute second millisecond, day of week, day of year, week of year)
```

**The same on all 18 segments, one by one. No defect caught.** Java facts pinned:

- epoch 0 is Thursday 1970-01-01 (`day_of_week` 5, `day_of_year` 1, `week_of_year` 10);
  `t:-1` is 1969-12-31 23:59:59.999;
- **a lenient calendar accepts 2000-02-29, and carries 2000-02-30 over to 2000-03-01**; under a strict calendar (`l:0`),
  `s:2:13` throws `IllegalArgumentException` only at **the moment the instant is read** — it does not throw when the field is set;
- `add(MONTH,1)` carries across the year, `add(DATE,31)` reaches 1970-02-01, and `add(DAY_OF_YEAR,365)` reaches 1971-01-01;
- **`roll(MONTH,13)` does not carry** (it stays inside 1970) — this is the divide between roll and add;
- after clear, only the year is set, and the other fields fall back to the default of 1970-01-01 00:00:00.

3 mutation groups turned red (`/home/xilong/tmp/mut_118.py`, `mut_118d.py`): `SetLenient` always true,
the instant read is +1, and `mTime` is handed over directly without computing the time first. **Another two groups were confirmed to be equivalent mutations**: replacing `Calendar::Roll(field,
true)` with `Add` — GregorianCalendar rewrites `Roll(field, amount)` itself, and that is not the path taken;
setting the two "already set" marks after clear to true — the fields are all 0 and `mIsTimeSet` is already false, so what is computed is the same.

**One pitfall of my own while writing the probe** (worth recording): at first three lines started from "now" (`f;m`, and the two lines that set only year, month, and day),
and two runs of the reference values came out different — the hour, minute, and second inside the instant follow the machine clock. The fix is that every line first uses `t:0` or `c` to pin the instant.
**Wherever a table says "now", it is not a table.**

### 6.76 Field limits and the week year of Calendar (2026-10-27, 29 lines)

`testCalendar` 37 → 38 cases. §6.75 gave GregorianCalendar a run table. What this batch asks is **what a field
can actually take**: six questions asked together (minimum, maximum, the least of the maxima, the greatest of the minima, and the actual
maximum and minimum at this moment), because asking them apart does not show the divide between them. The calendar is likewise pinned at Greenwich. The reference oracle is the local JDK 17
(the probe has been taken into the repository: `test/libcore/probes/util/calendar/CA119.java` → `ca119.txt`).

```
22 lines  some instant × some field × six questions: ERA / YEAR / MONTH / DATE / DAY_OF_YEAR / DAY_OF_WEEK /
       WEEK_OF_YEAR / AM_PM / HOUR_OF_DAY / MINUTE / SECOND / MILLISECOND /
       DAY_OF_MONTH / DAY_OF_WEEK_IN_MONTH, the instants taken as epoch 0, 2000-02 (leap), 2001-02 (common),
       1999-12-31, 2100-01-01
 7 lines  week-year settings: firstDayOfWeek (Sunday/Monday) × minimalDaysInFirstWeek (1/3/4),
       asking WEEK_OF_YEAR, its actual maximum, and getWeekYear
```

**The same on all 29 lines, one by one. No defect caught.** Java facts pinned:

- **February of a leap year**: `getActualMaximum(MONTH)` and `getActualMaximum(DATE)` are two things —
  at 2000-02 the former answers 1 (months are counted from 0) and the latter answers 29; in a common year the latter answers 28;
- **`getMaximum(DATE)` always answers 31, while `getLeastMaximum(DATE)` answers 28** — "the maximum" and
  "the greatest of the minima" are not the same thing, and this pair is visible only when asked apart;
- `getActualMaximum(YEAR)` answers 292278994 (the upper bound of the Common Era), and `getActualMinimum(YEAR)` answers 1;
- field 17 (`ZONE_OFFSET`) is `ArrayIndexOutOfBoundsException` on all six questions — the internal array goes only to 16;
  this library answers `E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION`, the same meaning;
- **a week year can cross the year**: 1999-12-31, under "Sunday start, and the first week at least 3 days", belongs to week 1 of **2000**,
  `getWeekYear()` answers 2000, while `get(YEAR)` is still 1999.

All 2 mutation groups turned red (`/home/xilong/tmp/mut_119.py`).

### 6.77 Nineteen run segments of DirectByteBuffer, compared with Java line by line (2026-10-27, 19 segments)

`testDirectByteBuffer` 16 → 17 cases. §6.72 recorded this piece as "it wants a raw address" — this batch follows the
existing `MemoryBlock` practice in the directory: `malloc` a block of zeroed memory itself, hand it to `CDirectByteBuffer::New`, and release it when done.
The reference oracle is the local JDK 17 (the probe has been taken into the repository:
`test/libcore/probes/io/directbytebuffer/DB120.java` → `db120.txt`). What is asked is **the four numbers together**:
`position/limit/capacity/remaining` read out once, because `flip` and `compact` each move two of them,
and asking them apart does not show their relation.

**The same on all 19 segments, one by one. No defect caught.** Java facts pinned:

- a new buffer is 0/8/8/8; writing two is 2/8/8/6; after `flip` it is 0/2/8/2; `rewind` is 0/8/8/8;
- **`compact` moves what has not been read to the front**: write 61 62 63, read off 61 after flip, and after compact the position is 2,
  the limit is 8, and the first two bytes are 62 63;
- reading again at the bottom is `BufferUnderflowException`, and writing again when full is `BufferOverflowException`;
- a position out of bounds, a limit out of bounds, and a negative position are all `IllegalArgumentException`;
- **`reset` with no mark is `InvalidMarkException`**;
- **an absolute read `get(i)` is constrained only by the limit**: after flip to a limit of 0, `get(0)` is
  `IndexOutOfBoundsException`, and a read inside the limit and outside the position is legal.

All 2 mutation groups turned red (`/home/xilong/tmp/mut_120.py`): `flip` does not move the limit to the position,
and `clear` does not move the limit back to the capacity.

**Three places did not enter the table, each for a reason**: the byte-order line wants the coclass header of `ByteOrder`, and this directory's include
path does not have it; the two lines `duplicate` and `slice` hand back **another buffer**, and this table asks only the four numbers of one buffer.
If these three are to be asked, each needs a table of its own.

### 6.78 Whether those ICU classes can enter a table: the conclusion of one trial (2026-10-27, the conclusion is "a table cannot be built by copying the JDK")

§6.72 recorded `simpledateformat`, `formatter`, `regex`, `locale`, and `outputstreamwriter` as
"they go through ICU, and the reference oracle has to be confirmed first". This batch is that confirmation. The price is small. The conclusion follows.

**Three data sources, not one**:

| Who | Data used |
|---|---|
| the local JDK 17 | its own CLDR data (unrelated to the ICU library) |
| this library | **system ICU 70** (`ldd libcore.so` → `libicuuc.so.70`, `libicui18n.so.70`, `libicudata.so.70`) |
| Android 8 (the copy this library was ported from) | around ICU 58 |

So in these directories, "the same input, the two sides differ" is **first of all a different data version, not a different implementation**. Judging
this library by the JDK's answers, what is red is the data source, not a defect.

**Two measurements** (the probe has been taken into the repository, `test/libcore/probes/util/locale/LC121.java` → `lc121.txt`):

1. `Locale.forLanguageTag("zz-ZZ").getISO3Language()` on JDK 17 answers
   `MissingResourceException` — the language table has no `zz`, and taking the code throws. An answer of this kind, "a table lookup that finds nothing",
   changes with the data version;
2. this library's `ILocale` **has no ISO3 code-taking method at all** (only `GetLanguage` / `GetCountry` /
   `GetDisplayLanguage` / `GetDisplayCountry` / `GetDisplayVariant` / `ToLanguageTag`),
   so those two JDK methods do not even have a corresponding question here.

**So these three things are not done**: no reference-value table is built for these directories by copying the JDK; "display names differ" is not filed as a defect;
no mutation check is done on these directories (with no reference values there is no criterion). **To really do it, there first has to be "a Java base of the ICU version this library uses"** —
standing up those classes in Android 8's `libcore/luni` together with ICU 58. The cost is far higher than
the other batches of this round. This item is left here, for a later decision on whether to pay this cost.

~~**What can still be done**: the position of a regex syntax error.~~ — **This one does not hold either.** Checked the same day, 2026-10-27:
this library's regex answers only one `E_PATTERN_SYNTAX_EXCEPTION` (that one constant in `libcore/cdl/como/util/regex/Exceptions.cdl`),
and **there is no `index` out-parameter**; `Pattern::Compile`, on rejection, hands it back as it is
(the `return E_PATTERN_SYNTAX_EXCEPTION;` at the end of `libcore/src/como/util/regex/Pattern.cpp`),
and the caller cannot get "which character went wrong". Java's `PatternSyntaxException.getIndex()` has no counterpart here,
so the error-position surface does not even have a way to ask.

The only thing left that can still be touched is **the one bit of accept versus reject** (patterns that are obviously illegal, such as `"("`, `"["`, `"*"`, `"a{2,1}"`,
are rejected on both sides), but this decision itself comes from ICU's parser, and the edge cases change with the version — the same reason as the opening of this item,
so no table is built either. **Pattern parsing of `SimpleDateFormat`** is pure parsing and does not go through ICU data. It can still be done, and is left for the next batch.

### 6.79 A self-check of every table: twenty-six probes, twenty-six tables, whether the three line up (2026-10-27)

This batch opens no new table. What it does is check the work once through: **recompile and rerun, one by one,** the twenty-six Java probes in the repository,
compare the line counts they print right now with the line counts the reader is told in the README / the sections, and then see whether the chain "probe ↔ table ↔ document
section number" is broken anywhere. (Script `/home/xilong/tmp/audit_123.py`. The way to run it is javac + java,
`TZ=UTC`.)

| Probe | Lines | Where the table is | Section |
|---|---|---|---|
| `core/byte/BY103.java` | 57 | `test/libcore/como/core/byte` | §6.61 |
| `core/character/CH104.java` | 40 | `core/character` | §6.62 |
| `core/double/D94.java` | 74 (double 41 + float 33) | `core/double`, `core/float` | §6.52 |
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
| `util/locale/LC121.java` | 31 | no table is built (§6.78) | §6.78 |

**Result: all twenty-six probes compiled, and all ran out the expected shape; twenty-five line counts agree with the record, one does not,
and it has been fixed**:

- `core/double/D94.java` prints **74** lines, while the README said 41 — 41 is only the double half,
  and the other 33 lines (26 float values + 7 pairs) feed the `core/float` table (the latter half of §6.52). The README was changed to
  "74 (41 for double, 33 for float)".

**A few points worth recording**:

1. there is an implicit convention between a probe and a table: **the number of lines a probe prints ≥ the number of lines in the table**, and the difference is the lines "filed as a deviation,
   deliberately not entered in the table" (for example `BO99` prints 28 / 25 enter the table, `BAI108` 26 / 25, `DB120` 22 / 19).
   This self-check did not let any table's line count **exceed** the probe, which says there is no line written in out of nothing;
2. every table's file keeps its own **line-count macro** (`HOW_MANY_...`), and what the case asserts is equality line by line,
   so "a table short one line" will not be let pass silently;
3. the self-check script does not go into the repository (it only reruns the probes), but the **line-count table** it runs out went into the README and this section's
   comparison table — the next time it is run, comparing these two numbers tells whether anything drifted.

### 6.80 Inside one family, who follows the rule and who does not (2026-10-27, a summary across batches)

This batch opens no new table. What it does is **gather the facts of the same family that are scattered across the batches**. Each of them was checked in the table of its own time,
but only side by side do you see "who in the same family differs from whom" — and that is exactly the place most easily copied wrong when writing new code.

#### 1. Five siblings of `compare`: two normalize, three answer the difference (§6.58, §6.59, §5.40, §5.41, §6.62)

| Class | How Java answers | This library |
|---|---|---|
| `Integer.compare` | `-1 / 0 / 1` | the same |
| `Long.compare` | `-1 / 0 / 1` | the same |
| `Short.compare` | **`x - y` (the difference)** | the same after the change (§5.40) |
| `Byte.compare` | **`x - y`** | the same after the change (§5.41) |
| `Character.compare` | **`x - y`** | the same to begin with (§6.62) |

**The rule**: the three narrow ones (`Short` / `Byte` / `Character`) answer the difference, and the two wide ones answer the sign. The original text was first written as
"all of them normalize", and each of two batches hit it once (§5.40 and §5.41 are the fixes; §6.62 is one I remembered wrong, and withdrew after checking).

#### 2. The unsigned reading (§6.59, §6.60, §6.61, §8 item 14)

- `parseUnsignedLong("18446744073709551615")` answers **-1**: those 64 ones are read as a signed value;
  `parseLong` of the same string is `NumberFormatException`;
- `parseUnsignedLong("-1")` **rejects** — an unsigned reading does not accept a minus sign;
- `divideUnsigned` / `remainderUnsigned` / `compareUnsigned` treat a negative number as the largest number:
  `divideUnsigned(-1, 2)` answers 9223372036854775807, and `compareUnsigned(-1, 2)` answers 1;
- when the divisor is zero, those two are **`ArithmeticException`** (not something else);
- **one deviation**: `toUnsignedString(value, radix)` for a radix outside the range (0, 1, 37, -1). Java always
  **falls back to decimal**, and never throws; this library answers `E_NUMBER_FORMAT_EXCEPTION` (§8 item 14, a choice written into the contract).

#### 3. Narrowing a floating-point value to an integer (§5.38)

The three sentences of JLS 5.1.3 together: **NaN → 0**, **saturate when out of range** to that kind of number's MAX / MIN, and otherwise **truncate toward zero**;
and `byte` / `short` are **converted as `int` first, then truncated** (so `(byte)1.797e308` is -1, not 0).
This library originally used a C++ cast directly. On x86, out of range gives MIN or 0. Four places (`Byte/Short/Integer/Long` ×
`double/float`) were changed together.

#### 4. After close, who rejects and who does not (§5.43, §6.66–§6.71, §8 item 13)

| Class | After close | This library |
|---|---|---|
| `BufferedOutputStream` | **still accepts** (it only enters the buffer, and if the layer underneath tolerates it, there is no error) | rejects (`E_IO_EXCEPTION`, §8 item 13) |
| `BufferedWriter` | rejects (both a write and `flush` are `IOException`) | the same |
| `StringWriter` | **does nothing**, and writing continues | the same |
| `StringReader` | all five questions (read / ready / reset / mark / skip) **reject** | three places were not checked before, and have been filled in (§5.43) |
| `ByteArrayInputStream` | **there is no such thing as "closed"** | the same |
| `FileInputStream` / `FileOutputStream` | both a read and a write are `IOException`, and closing once more reports no error | the same |

**The lesson**: "closed" is the same as not closed if even one place is missed (§5.43), and Java itself, inside this family, is **not
uniform either** — buffered writing has two ways of doing it, and buffered reading simply does not have this concept.

#### 5. How long a mark (`mark`) holds (§6.54, §6.56, §6.66, §6.67)

| Class | When the mark expires |
|---|---|
| `BufferedInputStream` | **it expires by how much has been read past it**: the limit is "how much has been read after the mark", and the same limit gives different answers under different buffer sizes |
| `ByteArrayInputStream` | **never expires** (the bytes are all in hand) |
| `StringReader` | **never expires**, and `reset` with no mark lands on the start (it is not an error) |
| `PushbackInputStream` | `markSupported` answers false, and `reset` answers `IOException` |

#### 6. A negative `skip` (§6.55, §6.66–§6.71, §8 item 18)

Most answer **0** (`ByteArrayInputStream`, `StringReader`, and the contract of `InputStream.skip`);
`DataInputStream.skipBytes` answers **the count actually skipped**; and `FileInputStream.skip(-1)` in Java is
**`IOException`**, while this library answers **-1** and reports no error (§8 item 18, recorded only, not changed).

#### 7. Two pitfalls of "reading one object" (§6.69)

1. **`GetLength()` of `String` counts characters, and `operator[]` indexes UTF-8 bytes** — they happen to agree only on pure
   ASCII; looking at a `String` character by character must use `GetChar(i)`;
2. when assembling an answer, **do not use "whether the string length is zero" to decide whether it is the first answer** — the first answer may itself be an empty string
   (`readUTF` of a length of zero), and that way one separator is missing.

#### 8. Three "cannots" of the reference oracle itself (§8 items 16 and 19, §6.78)

- **a version difference**: `toRadians` / `toDegrees` (Android and JDK 17 are written differently, and differ by 1 ulp);
- **identity hash**: `MathContext.hashCode()` is built on the identity hash of an enumeration constant, and is not stable across machines;
- **different data sources**: everything that goes through ICU (`Locale` / formatting / the edges of regex). The JDK uses its own CLDR,
  this library uses system ICU 70, and Android 8 is ICU 58 — when the two sides differ, it is first of all a different **data version**.

---

**How to use this section**: when writing new code, look here first for which family it belongs to. Every cell in the tables can be followed, by section number, back to
that batch's probe and reference values. It is not a retelling.

### 6.81 An audit of empty implementations: one hundred twenty-one down to fifty-five, then down to "nothing that should be changed" (2026-10-27)

§5.44 and §5.45 fixed, in a row, two places where "Java has behavior, and this library has only the one sentence `return
E_UNSUPPORTED_OPERATION_EXCEPTION;`". So this batch counted this whole kind, to see whether any remain.

```
grep -rn "return E_UNSUPPORTED_OPERATION_EXCEPTION;" --include=*.cpp libcore/src | wc -l
121
```

Most of the 121 places are not "the whole method is a stub" — some are one line inside a branch (for example one path of `IsSupported`).
Filtered by "the method body is only this one sentence", **55 places** remain. Looked at one by one, **not one place should be changed**. The reasons fall into three kinds:

**1. Java itself also throws (faithful)**:

| Place | The same place in Java |
|---|---|
| `CharsetDecoder::IsCharsetDetected` / `GetDetectedCharset` | `UnsupportedOperationException` (measured: the local JDK 17 does throw) |
| `Calendar::GetWeekYear` / `SetWeekDate` / `GetWeeksInWeekYear` (the base class) | the base class throws `UnsupportedOperationException`; what can answer is the subclass |
| `NumberFormat::GetRoundingMode` / `SetRoundingMode` / `GetCurrency` / `SetCurrency` (the base class) | the base class throws the same way; what can answer is `DecimalFormat` |
| `AbstractList::Set/Add/Remove`, `AbstractCollection::Add`, `AbstractMap::Put`, `Arrays::Remove` | the default implementation of an abstract collection is to throw |
| `Thread::Stop/Destroy/Suspend/Resume` | from Java 8 on, it throws the same way |
| the seventeen `SetXxx`/`AddXxx` of `ImmutableGregorianDate` | the name itself says it cannot be changed, and Java throws the same way |
| `ByteBuffer::SetAccessible`, `File::ToURL` | an opening this library added itself. `como/net/IURL.cdl` states plainly that there is no IURL to hand over |

**2. The concrete class has filled it in (the base-class stub is right)**: the three families above can all answer in a subclass —
`GregorianCalendar::GetWeekYear/SetWeekDate/GetWeeksInWeekYear` are all implemented (the
`getWeekYear` line of the table in §6.75 is the check: 1999-12-31 answers 2000); `DecimalFormat::GetRoundingMode/GetCurrency`
are both implemented (the latter reaches `mSymbols->GetCurrency`).

**3. The measure for whether a stub is a defect** (the thing most worth keeping from this batch):

> **Look at whether the same method in Java can answer a value.** If Java itself throws `UnsupportedOperationException`,
> this side answering `E_UNSUPPORTED_OPERATION_EXCEPTION` is **faithful**; if Java can answer a value and this side is still a stub,
> that is a **defect**.

Looking back by this measure: `StringUtils::ToString(str, charset)` of §5.44 and
`ByteArrayOutputStream::toString(charset)` of §5.45 are defects exactly because **Java can answer a value in the same place**
(`new String(bytes, "utf-8")` and `baos.toString("utf-8")`). Both places are fixed now,
and each is pinned by a table or a case.

**So the conclusion of this batch is: this kind, as of here, has nothing left that should be changed.** If there is still work on the implementation side, it is not on "empty methods", but on
**incomplete behavior** — that has to be found by new reference-value tables, which is exactly what the thirty-odd batches before this were doing.

### 6.82 A review of eight fixes: they are really only four shapes (2026-10-27)

This round (batches 92–127) fixed eight places. Looked at alone they are eight stories. Side by side they are only four shapes — recorded here, more useful than the stories
one by one.

| # | Where | What was fixed | Shape |
|---|---|---|---|
| 1 | §5.37 `FloatingDecimal` | the two questions about an exceptional value only write a log, answer `NOERROR`, and **wrote not a single character into the out-parameter** | reported success but wrote no result |
| 2 | §5.38 `CDouble` / `CFloat` | the four narrowings use a C++ cast, not JLS 5.1.3 (NaN→0, saturate when out of range, convert as int first and then truncate) | taking the language's default as the specification |
| 3 | §5.39 `BitSet` | the no-argument construction does not `InitWords(64)`, and `size()` answers 0 | constructed, but the state was not set up |
| 4 | §5.40 `Short.compare` | answers the sign (-1/0/1); Java answers **the difference** | copied the wrong sibling |
| 5 | §5.41 `Byte.compare` | the same as above | copied the wrong sibling |
| 6 | §5.42 `MathContext.toString` | the rounding mode is printed as an **ordinal**; Java prints the **name**, so the text cannot be read back | taking the language's default as the specification |
| 7 | §5.43 `StringReader` | after close, the three questions `ready` / `reset` / `mark` still answer; Java rejects in every case | inside the same class, some checked and some did not |
| 8 | §5.45 `ByteArrayOutputStream.toString(charset)` | decode to text first and then take the bytes, and **two decodings** drop the original bytes in the middle | taking the language's default as the specification |

**Four shapes**:

**1. Taking the language's default as the specification (2, 6, 8)** — three places, the largest kind of this round. C++ `static_cast`
guarantees nothing about a number that does not fit; `String::Format("%d", enum)` prints the ordinal; `String(bytes)` is
**decoding**, not "stuffing bytes into characters". All three are "the code reads smoothly, it compiles, and it is also right on common inputs".
The mistake is taking the default behavior of the language in use as Java's semantics.

**2. Inside the same class, some checked and some did not (1, 7)** — of the four questions of `FloatingDecimal`, two reject and two
only write a log; of the five questions of `StringReader`, two checked "whether it is closed" and three did not. **Its own people are the criterion**:
the writing of another place in the same class has already laid the answer out.

**3. Copied the wrong sibling (4, 5)** — of the five siblings of `compare`, `Integer`/`Long` normalize, and `Short`/`Byte`/
`Character` answer the difference. The first two were written following normalization, and that one was copied wrong.

**4. Constructed, but the state was not set up (3)** — the object was constructed, and the method can answer, but the invariant that should have been established at construction
was not built (one word of empty slots).

**Why the original cases caught none of them** (this is the line most worth recording):

| The place that was fixed | Why the original case was green |
|---|---|
| `Short.compare` / `Byte.compare` | only pairs whose difference is ±1 were used, and the two writings are the same value on those pairs |
| narrowing of `CDouble` | the values used all fall inside the int range, and a cast and saturation are the same value |
| `BitSet` with no argument | only "whether `size()` grew after a set" was asked, and the `size()` of one just constructed was never asked |
| `MathContext.toString` | only that it prints something was asserted, and the string it printed was never **read back** |
| `StringReader` after close | only "read after close" was asked, and "ready / reset / mark after close" was never asked |
| the charset of `ByteArrayOutputStream` | that family never entered the table to begin with (a stub), and the two writings are the same value on ASCII input |

**What they share: every place was tested on an input where "the two writings happen to be the same value".** This is also why the way of this round is
**take the reference-value table first, then change**: the point of the table is not to test a few more lines, but to open up the stretch where "they happen to be the same value" — take corner values
(±0, MAX/MIN, subnormals, `0x80`), take pairs (±7 against ±2), and take a round trip (print it and read it back).

**Three for whoever comes later**:

1. wherever there is a "conversion", ask **how the specification writes it**, and do not ask "does the code run" — `static_cast`, `%d`, and
   string construction are three places that have already gone wrong;
2. wherever "one place in the same class checked some condition", look through the rest of the places — places of the same kind are criteria for each other;
3. wherever "there is a family of siblings", first see whether they are the same rule (the five siblings of `compare` split into two), and then start copying.

### 6.83 Text whose digits are not ASCII: Java reads by "what this character counts as", and this library was already right (2026-10-27, 10 lines)

`testInteger` 28 → 29 cases. Following the "take the corners" idea of §6.82, ask something that was never asked: what happens when the digits in the text are not
ASCII. The reference oracle is the local JDK 17 (the probe has been taken into the repository:
`test/libcore/probes/core/integer/IN129.java` → `in129.txt`).

**The same on all 10 lines, one by one. This library was already right** — it goes through `Character::Digit`, the same set of rules as Java:

- 123 written in fullwidth (`ff11 ff12 ff13`), Arabic-Indic (`0661 0662 0663`), Devanagari (`0967 0968 0969`),
  and Extended Arabic-Indic (`06f1 06f2 06f3`) **answers 123 / 291 / 1371 at all three radices 10/16/36**
  — Java reads by "what this character counts as in this radix", and it has nothing to do with which block it is written in;
- **`U+00B2` (superscript two) is rejected**: it has a numeric value, but `Character.digit(c, radix)` does not accept it as a digit of this radix.
  "Has a numeric value" and "is a digit" are two things — this is the line most easily gotten wrong in a parser written by hand;
- **a fullwidth plus (`ff0b`) is not a plus sign**: only the ASCII `+` / `-` count as signs, and the fullwidth ones do not;
- a space in the middle of the digits is still rejected; mixing ASCII one with fullwidth two is allowed (`12` / `18` / `38`).

All 2 mutation groups turned red (`/home/xilong/tmp/mut_129.py`): accept only ASCII digits, and count anything with a numeric value as a digit.

**This batch does not finish by writing "no defect caught"**: these lines now pin three rules that are easy to change wrong, of which
"superscript two is not a digit" and "a fullwidth plus is not a sign" are exactly the most common wrong ways of a parser written by hand.

### 6.84 decode and parseInt: two sets of rules, and this library is right on both (2026-10-27, 34 lines)

`testInteger` 29 → 30 cases. `decode` and `parseInt` are **two sets of rules**, and this pair was never asked side by side:
`decode` accepts the three hexadecimal writings `0x` / `0X` / `#`, and also accepts the octal writing of a leading `0`, and `parseInt` accepts none of them.
The reference oracle is the local JDK 17 (the probe has been taken into the repository:
`test/libcore/probes/core/integer/IN130.java` → `in130.txt`).

**The same on all 34 lines, one by one. This library was already right.** Java facts pinned:

- the four writings side by side: `10` answers 10, `010` answers **8**, `0x10` answers 16, `#10` answers 16, and `0X10` answers 16;
- **the sign must be outside the radix prefix**: `-0x10` answers -16, `-010` answers -8, and `+0x10` answers 16; `+-1`, `+`, `-`,
  and an empty string are rejected in every case;
- no digits after `0x` is a rejection; **`0b10` is not accepted** (Java has no binary prefix); `0xg` is rejected; a space before or after is rejected;
- **out of range is read by bits**: `0xffffffff` answers **-1**, and `077777777777` answers -1 (it is not a rejection, and it is not 4294967295);
- `00` answers 0 (there is another zero after the leading zero, and it is still read as octal).

All 2 mutation groups turned red (`/home/xilong/tmp/mut_130.py`): a leading zero no longer counts as octal, and `#` no longer counts as hexadecimal.

**One limit of the interpreter, not a gap in this library**: the reference values have a "empty text" line (it answers `NumberFormatException`),
but the generator filters each line's spec as non-empty, and the empty string was filtered out, so the table is 34 lines rather than 35. To fill it in,
the generator needs a branch "the spec may be an empty string".

### 6.85 decode of Short: read as a wide number first, then check the range by the narrow width (2026-10-27, 34 lines)

`testShort` 17 → 18 cases. The rule of `decode` on a narrow type differs from `parseInt`: it **reads as a wide integer first**
(accepting `0x`/`0X`/`#`/a leading zero), and **then checks the range by the target width**. What this batch asks is that latter half. The reference values are taken from the fifth column of the table in §6.84 (the same batch of text as the Integer table).

**The same on all 34 lines, one by one. This library was already right.** Facts pinned:

- `0x7fff` answers 32767, while `0x8000` answers **`NumberFormatException`** (32768 does not fit in a short);
- `0177777` (65535), `0xffffffff`, and `077777777777` are all rejected;
- `-0x10` answers -16, `0x7f` answers 127, and `0377` answers 255;
- the syntax half is the same as Integer: `0b10` is not accepted, the sign must be outside the prefix, and an empty string and whitespace are both rejected.

1 mutation group turned red: remove `i < MIN || i > MAX` in `StringUtils::ParseShort`, and those six lines go red at once.

**One mistake of my own, recorded as it is**: the first version got the column count of the reference values wrong (`part[3]` is the Long column, and Short is
`part[4]`), so six lines came out "red", and I once thought this library lacked the range check. After checking, this library has been checking all along. What was wrong was only the column I took.
**The value of the table is here too: it exposed my wrong column as six red lines at once, rather than letting it pass quietly.**

### 6.86 The decode family is complete at four widths: the same batch of text, four ranges (2026-10-27, 34 lines ×2)

`testByte` 18 → 19 cases, `testLong` 23 → 24 cases. The reference values are still taken from the table in §6.84 (the same batch of text, columns 3 and 5 of the same batch of
Java answers), so **the four decode tables of Integer, Short, Byte, and Long are the same batch of text
compared at four widths**.

**The 34 lines of both tables are the same one by one. This library was already right.** What is pinned is the "check the range by width" half:

| Text | int | long | short | byte |
|---|---|---|---|---|
| `0x7f` | 127 | 127 | 127 | 127 |
| `0x80` | 128 | 128 | 128 | **rejected** |
| `0x7fff` | 32767 | 32767 | 32767 | **rejected** |
| `0x8000` | 32768 | 32768 | **rejected** | rejected |
| `0x7fffffff` | 2147483647 | 2147483647 | rejected | rejected |
| `077777777777` | **-1** | 8589934591 | rejected | rejected |

The last line is the most valuable cell of this family: the same text, **the int one is read by bits as -1** (32 bits do not fit,
and `decode` takes the by-bits line of `parseInt`), **the long one answers 8589934591** (it fits), and the two narrow widths
reject in every case. Three sets of answers, one text.

1 mutation group turned red (the range check of `ParseByte` is removed, and those six lines of Byte go red at once).

**This family is closed here**: `decode` of all four widths has a table, and they are criteria for each other — later, whoever changes one of them,
the other three tables are its most direct comparison.

### 6.87 valueOf and decode: the same batch of text, and the two entries are exactly opposite (2026-10-27, 10 lines)

`testInteger` 30 → 31 cases. Three entries, three sets of rules, of which `valueOf` and `decode` are the easiest to mix:

| Text | `valueOf` | `decode` |
|---|---|---|
| `10` | 10 | 10 |
| `010` | **10** | **8** |
| `0x10` | **rejected** | **16** |
| `#10` | rejected | 16 |
| `-0x10` | rejected | -16 |
| `" 10"` / `"10 "` | rejected | rejected |
| empty text | rejected | rejected |
| `2147483648` | rejected | rejected |

**`valueOf` accepts only decimal**: `010` is ten, and `0x10` is rejected; while `decode` reads `010` as 8 and `0x10` as 16.
The same batch of text, and the two entries are **exactly opposite** on "a writing that carries a radix". The same on all 10 lines, one by one. This library was already right
(reference oracle: the local JDK 17, probe `test/libcore/probes/core/integer/IN133.java` → `in133.txt`).

**Those 11 lines of `getInteger` did not enter this table**: the existing
`WhatIsReadOfTheSystemPropertiesAsJavaDoes` in the directory already covers it with handwritten assertions (a missing property answers null,
out of range answers null, the three writings `0x`/`#`/a leading zero, and `-0x10` answers -16). This batch does not repeat it.

**The line §6.84 owed is filled in along the way**: this table **has empty text** (it answers `NumberFormatException`) —
this batch's generator takes the column in place, and does not pass through the "spec is non-empty" judgment, so empty text entered a table for the first time.

### 6.88 valueOf of Short: parseShort plus one layer of boxing, side by side with decode (2026-10-27, 13 lines)

`testShort` 18 → 19 cases. `valueOf` is `parseShort` plus one layer of boxing: **it accepts only decimal, and checks the range by this width**,
side by side with `decode` and not on top of it — `decode` reads a radix prefix, and `valueOf` rejects in every case.

| Text | `valueOf` | `decode` |
|---|---|---|
| `010` | 10 | 8 |
| `0x10` | rejected | 16 |
| `32767` | 32767 | 32767 |
| `32768` | **rejected** | **rejected** |
| `-32769` | rejected | rejected |

The same on all 13 lines, one by one. This library was already right. 1 mutation group turned red (remove the range check of `ParseShort`).

**The division of labor of this family is recorded here**: `parseXxx` and `valueOf` are **the same path** (the latter only adds one layer of boxing),
`decode` is another (it accepts three more radix writings), and `getInteger`/`getLong` is the third (it reads a system property,
and when it cannot read one **answers null and does not throw**). Four entries, four criteria, and each has a table or a handwritten case.

### 6.89 valueOf is complete at four widths, and one number is corrected (2026-10-27, 13 lines ×2)

`testLong` 24 → 25 cases, `testByte` 19 → 20 cases. The reference values are the same batch of text as the Short table of §6.88, so
`valueOf` also has a comparison at four widths:

| Text | int | long | short | byte |
|---|---|---|---|---|
| `10` | 10 | 10 | 10 | 10 |
| `010` | 10 | 10 | 10 | 10 |
| `0x10` | rejected | rejected | rejected | rejected |
| `32767` | 32767 | 32767 | 32767 | **rejected** |
| `32768` | 32768 | 32768 | **rejected** | rejected |
| `128` | 128 | 128 | 128 | **rejected** |
| `2147483648` | rejected | 2147483648 | rejected | rejected |
| empty text | rejected | rejected | rejected | rejected |

**`010` answers 10 at all four widths** — exactly side by side with the decode table of §6.86 (which answers 8): the same batch of text,
`valueOf` is decimal in every case, and `decode` reads by the prefix in every case.

The 13 lines of both tables are the same one by one. This library was already right. **The mutations were not run again on their own**: these two tables walk the path already checked in §6.88
(the range check of `ParseShort` / `ParseByte`). When that check is removed, the Short table already turned red in batch 134.

**One correction of a number**: the message of this batch's commit `e8d56625` writes "3517 cases". The suite is actually **3518 cases**
(testLong +1, testByte +1 = 3516 + 2). Go by this section.

### 6.90 Long.getLong: the fourth entry, and the text-entry matrix is complete here (2026-10-27, 12 lines)

`testLong` 25 → 26 cases. `getLong` is not `valueOf`: it reads a system property by **the rules of decode**,
and **when it cannot read one it answers null and does not throw**; the second column is the shape "with a default value".

| Property value | `getLong(name)` | `getLong(name, 7)` |
|---|---|---|
| `10` | 10 | 10 |
| `0x10` / `#10` | 16 | 16 |
| `010` | **8** | 8 |
| `" 10 "` / `abc` / empty string / does not exist | **null** | 7 |
| `0x100000000` | 4294967296 | 4294967296 |
| `9223372036854775808` | **null** | 7 |
| `0x7fffffffffffffff` | 9223372036854775807 | the same |

The same on all 12 lines, one by one. This library was already right.

**The text-entry matrix is complete here** (four entries × four widths):

| Entry | Rule | When it cannot be read | Where the criterion is |
|---|---|---|---|
| `parseXxx` | decimal only | throws | the three parse tables of §6.60–§6.62 |
| `valueOf` | decimal only, then check the range by width | throws | §6.88, §6.89 |
| `decode` | accepts `0x`/`0X`/`#`/a leading zero, then checks the range by width | throws | §6.84, §6.85, §6.86 |
| `getInteger` / `getLong` | reads a property by the rules of decode | **answers null** | the existing handwritten case, §6.90 |

The differences of the four entries are all in this table: **the same text `010`, parse/valueOf answer 10, and decode and getXxx answer 8**;
the same `0x10`, parse/valueOf reject, and decode and getXxx answer 16. These are the two cells of this family most easily copied wrong.

### 6.91 The conclusion of this round, and the next step (2026-10-27, wrap-up)

This section records nothing new. It gathers the conclusions scattered through the dozens of sections above into one stretch of text, for the person who takes it over to finish reading in ten minutes.

#### 1. What was done

| | |
|---|---|
| new "what Java answers" reference-value tables | **35** (each from 10 to 483 lines) |
| cases | 3475 → **3519** (+44) |
| real defects fixed | **8** (four shapes, see §6.82) |
| from a stub to an implementation | 1 (the charset branch of `StringUtils`, §5.44) |
| deviations filed as "should not be changed / cannot be changed" | **14** (the whole of §8) |
| mutation checks | 150 groups turned red, 14 groups confirmed to be the same value, equivalent |
| reference probes that can be rerun | **31**, all under `test/libcore/probes/`, and the README states which table each one feeds |

#### 2. Which surfaces are already pinned (there is a table, and a change is found at once)

The whole static surface of the numeric classes (the ones in `Integer` / `Long` / `Short` / `Byte` / `Character` / `Math` that the specification makes
exact), the text and the bits of floating point (`FloatingDecimal`, `Double`, `Float`), big numbers and rounding (the two families of `BigDecimal`,
`MathContext`), sets and bit maps (`BitSet`), calendars (`Calendar` and `GregorianCalendar`, pinned at
Greenwich), the runs of the streams in `io` (buffered, byte array, pushback, file, data stream, character streams for reading and writing,
direct buffer), `BigInteger` / `FDBigInteger`. **A change in these places has a criterion as soon as the suite is run once.**

#### 3. Deliberately not touched (there is a reason; it is not an omission)

- **what goes through ICU** (`Locale`, `SimpleDateFormat`, `Formatter`, `Regex`, `OutputStreamWriter`):
  the JDK carries its own CLDR, this library links system ICU 70, and Android 8 is ICU 58 — when the two sides differ, it is first of all a different **data version**,
  and taking the JDK as reference values would judge a correct implementation red (§6.78 has a measurement);
- **what the reference oracle cannot ask**: `Math.toRadians` / `toDegrees` (a version difference of 1 ulp), `MathContext.hashCode`
  (the identity hash of an enumeration), and the divide between `String[ ]` and `String.charAt` (`operator[]` counts bytes, §6.69);
- **where the contracts differ on the two sides**: the code-point family (one side takes `int` and the other takes `Char`, §6.62).

#### 4. The eight places that were fixed are only four shapes (§6.82)

**Taking the language's default as the specification** (3 places, the most), **inside the same class some checked and some did not** (2 places), **copied the wrong sibling**
(2 places), and **constructed without the invariant set up** (1 place). And the reason they were never found is that **every place was tested on an input where "the two
writings happen to be the same value"**.

#### 5. Three directions for the next step (ordered by cost)

1. **zero cost**: keep adding lines to existing tables by the "take the corners" idea of §6.82 — the latter half of this round was done this way
   (non-ASCII digits, `decode` at four widths, `valueOf` at four widths), and each batch can pin a few rules that are easy to change wrong;
2. **small cost**: there are still a few places of "incomplete behavior" in `io` and `util` (not an empty method; a branch was not finished) —
   the way to find them is to compare against a table of the same family that is already pinned. For example, `BufferedWriter` and `BufferedOutputStream` do not agree on
   the handling of "after close" (§8 item 13 records one place);
3. **large cost**: to touch the ICU family, "a Java base of the ICU version this library uses" has to be stood up first (those classes of Android 8's
   `libcore/luni`, together with ICU 58). §6.78 estimated it, and the cost is far higher than any batch of this round.

#### 6. Three left on the method

1. **take the reference-value table first, then change the implementation** — the point of the table is not to test a few more lines, but to open up the stretch where "they happen to be the same value";
2. **a mutation has to have teeth**: before a mutation of the "boundary check" kind, first make a mutation that is bound to be observable (for example, write one byte short)
   and confirm the table is not empty (the lesson of §6.71);
3. **an equivalent mutation has to be cleared up and written down** — this round has 14 groups, and each one recorded "why it cannot be seen from the outside".
   They say more about the layering of the code than the 150 groups that went red.

### 6.92 Twelve characters that specifically catch copying a table (2026-10-27, 12 lines)

`testCharacter` 16 → 17 cases. Following the "zero cost" column of §6.91, add corners to an existing table: every one picked is a character that **would be written wrong by writing along a
char table in passing**.

| Character | `digit(c,10)` / `digit(c,16)` | upper | lower | type |
|---|---|---|---|---|
| `ß` 00df | -1 / -1 | **00df (unchanged)** | 00df | 2 |
| `İ` 0130 | -1 / -1 | 0130 | **0069 (drops the dot)** | 1 |
| `ς` 03c2 | -1 / -1 | **03a3** | 03c2 | 2 |
| `Σ` 03a3 | -1 / -1 | 03a3 | **03c3 (not the final form)** | 1 |
| `ǅ` 01c5 | -1 / -1 | 01c4 | 01c6 | 3 |
| `ı` 0131 | -1 / -1 | **0049 (not İ)** | 0131 | 2 |
| `Ａ` ff41 | **-1 / 10** | ff21 | ff41 | 2 |
| `１` ff11 | 1 / 1 | ff11 | ff11 | 9 |
| `١` 0661 | 1 / 1 | 0661 | 0661 | 9 |
| `²` 00b2 | -1 / -1 | 00b2 | 00b2 | 11 |

**A few reasons they get written wrong**: the upper case SS of `ß` is **two characters**, and a single-character mapping cannot give it back; the lower case of `İ` is, by
language, `i` plus a combining dot, and what Java gives is **only `i`**; `ς` and `σ` cannot be told apart in most languages, but
"upper case and then lower case" **does not** come back to the final form; fullwidth Ａ **counts as the digit 10** in hexadecimal, and does not count in decimal.

The same on all 12 lines, one by one. This library was already right (it goes through ICU's category tables, and these lines happen to agree with Java — which also says
"going through ICU" is not "bound to differ". It is only that **when they differ, it cannot be taken as a defect**. See §6.78).

### 6.93 Non-ASCII digits moved to the second width: Short (2026-10-27, 11 lines)

`testShort` 19 → 20 cases. The same thing §6.83 did on `int`, moved to `short` and asked again:
digits written in fullwidth, Arabic-Indic, Devanagari, and Extended Arabic-Indic, and how they are read at the two radices 10 and 16.

**The same on all 11 lines, one by one. This library was already right** (it goes through `Character::Digit`, the same set of rules as Java).

The most valuable line this batch adds: **five fullwidth digits `12345`, read as hexadecimal, are 74565, and do not fit in a short** —
so "the character is a digit" and "this number fits" are **two things, and each governs one stretch, in order**: read it as a wide number by the radix first, then check the range by the width.
The same divide seen on `decode` in §6.85. Here it is that divide's shadow on `parseShort`.

The rest is the same as §6.83: `U+00B2` is not a digit, a fullwidth plus is not a sign, a space in the middle of the digits is still rejected, and mixing ASCII with fullwidth
is allowed (`12` / `18`).

**Why it is worth asking again for a second width**: the parsing of these three classes goes through the same `StringUtils`, but **the range
judgment is in each one's own `ParseXxx`** (§6.85 recorded those three lines `i < MIN || i > MAX`). The same batch of text, the same
reading, three different boundaries — each should have a criterion, and one cannot be tested alone just because "they look the same".

### 6.94 Non-ASCII digits at three widths, and the answers can be looked at side by side (2026-10-27, 11 lines)

`testByte` 20 → 21 cases. The same batch of text read once more at the third width (also the narrowest), at the two radices 10 and 16.
**The same on all 11 lines, one by one. This library was already right.**

| Text (fullwidth `１２３`) | radix 10 | radix 16 |
|---|---|---|
| `int` | 123 | 291 |
| `short` | 123 | 291 |
| `byte` | 123 | **rejected** (291 does not fit) |

Five fullwidth digits (`１２３４５`) are rejected at all three widths (read as decimal they are 12345, which already does not fit).

**This family is complete here**: non-ASCII digits of `parseXxx` have a table at all three widths int / short / byte, and they are
criteria for each other. It pushes to the bottom the divide seen on `decode` in §6.85 and on `short` in §6.93:
**read it as a wide number by the radix first, then check the range by the width** — the same text `１２３` is accepted at all three widths in decimal,
and in hexadecimal only int and short accept it.

### 6.95 Character.getType: one sample of each category (2026-10-27, 28 lines)

`testCharacter` 17 → 18 cases. `getType` is the one column of the `Character` table that was still coarse (originally only a coarse classification of 28 characters).
This batch takes a sample of each major Unicode category.

**The same on all 28 lines, one by one. This library was already right.** The places easiest to remember wrong:

| Character | Category | Why it is easy to get wrong |
|---|---|---|
| `0000` | **15 control** | it is not 0; 0 is "unassigned", and `0378` is the one |
| `00a0` | 12 separator | a no-break space counts as a separator |
| `00ad` | **16 format** | a soft hyphen is not a control |
| `005e` | **27 modifier symbol** | a circumflex is not punctuation |
| `d800` | **19 surrogate** | half a character has a category too |
| `ff21` / `3000` | 1 uppercase letter / 12 separator | a fullwidth letter is a letter, and a fullwidth space is a separator |

The rest follows Unicode's convention: `0301` combining accent 6, `0488` enclosing mark 7, `01c5` titlecase 3, `02b0` modifier letter 4,
`4e2d` other letter 5, `0660` decimal digit 9, `2160` letter number 10, `00b2` other number 11, `0024` currency 26,
`002b` math 25, `00a9` other symbol 28, `005f` connector punctuation 23, `2014` dash 20, `2028`/`2029` 13/14,
`e000` private use 18.

**This column is no longer coarse**: every category has a sample. Later, whoever changes the category table (this library goes through ICU), these 28 lines speak at once.

### 6.96 One attempt that was stopped: the four roundings of round were not made into a table (2026-10-27, not committed)

I tried to make a 16-line table for `Math.round` / `rint` / `floor` / `ceil` on ±0.5 and on extreme values, and **withdrew it halfway**.
The reason is written here, so it is not repeated next time.

- the reference values were taken to 16 lines (`0.5`, `-0.5`, `1.5`, `-1.5`, `2.5`, `-2.5`, `0.9999999999999999`, `1e-6`,
  `±0`, `2^52`, `2^63-1`, `MAX_VALUE`, `±inf`, NaN), and Java's answers are all clear;
- but the first run was already red on two lines, and **the red was not the same place**: one version said `-0.5` answers 1 (Java answers 0), and after the change
  the same `-0.5` answered 0 again, and the line changed to `0.9999999999999999` went red (expected 0, got 1). **Two reds point at
  different lines, which says my "expectation" and my "key" were misaligned somewhere**, and not that the implementation has two problems.

By the way of this round (item 6 of §6.91), **this is not the time to keep changing the implementation**: the criterion itself is not standing yet. So
`test/libcore/como/core/math/main.cpp` was reverted to HEAD, the table does not go into the repository, and only this record is left.

**The next time this is done, first do the check I skipped this time**: compare **the first column (the key) and the fourth column (the answer)** of the reference-value table
once through — the sixteen keys are generated in the order of `B[]`, and when I deleted a line I used a string match (the `bfe0...` line).
Once some line is deleted wrong or deleted twice, the "expectation" of every later line is shifted by one line as a whole. **A key in the table must be unique and come from the same source as the answer.**
That is the lesson this time.

### 6.171 Text and deep hash of `Arrays`: `ToString` / `DeepToString` / `DeepHashCode` (2026-11-02, 4 cases in the same directory)

§6.170 filled in `Sort`/`CopyOfRange`. This batch fills in the other three of the same family (`testArrays` 51 → **55 cases**):

- **`ToString`** (nine element types): the shape of `"[1, 2, 3]"` (brackets + a comma and a space); a `null` array is written
  `"null"` (Java does so), and an **empty** one (`Array<T>(0)`, not null) is written `"[]"` — the two must be separated on this side,
  and the cases pin one each. Element text goes through `StringUtils::ToString` (so floating point is Java's writing: `2.0` is not written as `2`),
  a character element writes itself, a `String` element writes bare text, and a `null` element writes `null`.
- **`DeepToString`** / **`DeepHashCode`**: the shape agrees with the existing `DeepEquals(Array<Array<String>>)`
  — this side expresses a nested array with `Array<Array<T>>`, so a deep question takes this type. An empty row is written `null`,
  the deep hash uses Java's lead-in of 1 + 31*, an empty row counts as 0, and a `null` array answers 0.

**Four cases**: the text of integer / empty / non-null empty / character / floating point / boolean / string (including a null element); the deep text of two rows plus one empty row;
the deep hash is the same, bit by bit, as the expected value of "the row hash computed by Java's lead-in" (including an empty row and a null array); the text shape of the other types (Long/
Byte/Short/Float/a single character). **All 3 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut160.py`):
no space after the comma, a `null` array written as `[]`, and the deep-hash lead-in changed from 1 to 0. Restoring the baseline is all green (55/55).

### 6.206 Index and time-zone blocks of `ZoneInfoDB`: damaged tzdata makes `GetAvailableIDs(offset)` segmentation-fault (B187, 2026-11-03)

After B185 fixed "a truncated TZif is taken as a time zone", **the next layer of the same attack machine** showed itself: a bad block now fails its
construction honestly, and the other half of `ZoneInfoDB` was not prepared to receive this failure.

The load path looks only at the header (`LoadData` → `ReadHeader`, the same as Android's `loadTzData`, and `validate()` is not on
the load path), so a file whose "header is legal and whose time-zone block is damaged" **loads normally**. After that:

- `MakeTimeZone(id)` → cache miss → `Create` → `MakeTimeZoneUncached` → `ReadTimeZone` fails →
  the ECode is thrown up as it is through `BasicLruCache::Get` (loud, acceptable);
- **`GetRawUtcOffsets()`**: it asks the cache id by id, the ECode of `mCache->Get` **is thrown away**, `value` is empty on failure,
  and then `ITimeZone::Probe(value)->GetRawOffset(offset)` — **calling a method on null, a segmentation fault**. And it is on
  the public path `TimeZone::GetAvailableIDs(rawOffset)`.

**Minimal reproduction** (a new case of `testZoneInfo`, the 23rd of 23 cases): use `TzDataBuilder` to build a legal tzdata
(one zone, raw offset 3600 seconds), clear the "TZif" magic of the first four bytes of the time-zone block, write it to a temporary file, and then
`TzData::LoadTzData(path)` — the load succeeds (the header is good), and then `GetAvailableIDs(3600000, &ids)`
**rc=139, core dumped**. After the change: it does not crash. A bad zone is not a zone (`MakeTimeZone`/`HasTimeZone`), and it matches no
offset (`GetAvailableIDs`). The good-file half is the control (1 id, 3600000 matches).

**The fix** (`GetRawUtcOffsets` changed to return ECode):

- `FAIL_RETURN(mCache->Get(...))`; when `nullptr == value`, log and answer `E_IO_EXCEPTION`;
- on failure, **do not write the half-finished result into `mRawUtcOffsetsCache`** (recompute next time, and do not cache the poison);
- `GetAvailableIDs(rawOffset, ids)` throws it up as it is; the signature `TimeZone::GetAvailableIDs(rawOffset)` is a static that cannot carry
  an error code out, and on failure it answers an empty array (the same sentence as "a zone that cannot be built matches no offset");
- along the way, the dropped `FAIL_RETURN(GetBufferIterator(...))` in `MakeTimeZoneUncached` was filled in — a file after close
  used to answer "there is no such zone" plus NOERROR.

**The Android comparison**: `create` of `ZoneInfoDB.java` wraps IOException into an IllegalStateException and throws it —
the same failure is a loud exception over there, and over here it became a dereference of a null value. The fix chosen is "failure travels", not
"answer 0 on failure": answering 0 would disguise a bad zone as Greenwich, and pollute the result of a query by offset.

**Test facility**: `libcore/inc/libcore/util/CMakeLists.txt` did not deploy `ZoneInfoDB.h` before. One COPY line was added.

**Regression**: the full suite, 243 binaries / 242 passed / 0 failed / 8 skipped / **3845 cases, zero failures**.

**Not swept this round**: the whole file of `io/IoUtils` was reviewed (the stat capacity / growth / truncation of `FileReader` agrees with Android,
and only one `Boolean valid` is uninitialized "in theory", filed as low risk); address-text parsing of `net` goes through libc `getaddrinfo`
(the same source as Android/bionic). COMO has no handwritten parsing surface, and `CURI` was already differentially compared against the Android source in batch 22.

### 6.205 A step in decimal parsing: a zero mantissa made `0e1025` answer infinity (B186, 2026-11-03)

Following the line "pick a component that reads outside bytes or parses by hand, and attack it", the second place is `StringToReal` (the whole implementation of `Double.parseDouble` /
`Float.parseFloat`, 800-odd lines). The attack is a **differential**: take the local JDK as the reference, feed a batch of decimal
corner scraps (a subnormal boundary, overflow, an over-long mantissa, negative zero), and compare `doubleToRawLongBits` one by one.

**Result: 19 of 20 are the same, and 1 differs — and it carries a step you can see at a glance.**
`0e1024` answers 0, and `0e1025` answers **Infinity**; `0e2147483647`, `0.0e999999`, and `0e999999999999999999`
likewise answer Infinity, and `-0e999999` answers `-Infinity`. Java answers 0 for all of them (a negative answers -0.0) — `0 * 10^n` for any n
is 0.

The root is **two shortcuts in `InitialParse` that look only at the exponent and not at the digits**:

- when the exponent does not fit in an int (`ParseInteger` fails), `pair.mInfinity = true` directly;
- when `pair.mE > 1024`, `mInfinity` directly (the comment says this is an experimental constant of HARMONY-6641).

Both conclude before the mantissa has been seen clearly. There is one more to go with them: `SpecialValue()` asks `mInfinity` before `mZero`,
so setting `mZero` alone is not enough. The infinity that was already set has to be taken back.

The fix: after the digit string is determined, and before the two shortcuts, look character by character at whether the mantissa is all `'0'` — if so, `mZero = true`,
`mInfinity = false`, and return directly. **This is "putting the check where the information is complete", not adding a layer of defense.**

The check: `testDouble` 21 → 22 cases (12 lines of Java reference values, compared by bit pattern, including the boundary pair `0e1024`/`0e1025` and the sign of negative zero).
Comparison before the change: 6 of the 12 lines were red. Reference oracles `/home/xilong/hd8t/tmp/jprobe/DEC.java` (20 decimal corner scraps,
of which 19 were already right, kept as the next baseline) and `ZERO.java` (the zero-mantissa family).

**Regression**: the full suite, 243 binaries / 242 passed / 0 failed / 8 skipped / **3844 cases, zero failures**.

### 6.204 Attacking a binary parser: a truncated `TZif` was taken as a time zone (B185, 2026-11-03)

This round changes the way of attacking: no longer picking a class with "few cases", but picking a component that **reads outside bytes**, and attacking it with truncation, out of bounds, and uninitialized memory.
The first place is `ZoneInfo::ReadTimeZone` — each time zone in tzdata is a stretch of TZif binary, field after field,
**and every field is read before the previous field has been confirmed to exist**, while the return codes of the six `it->Read*` are all thrown away.

`NioBufferIterator::CheckReadBounds`, when a read goes past the end, returns `E_INDEX_OUT_OF_BOUNDS_EXCEPTION` directly
**and does not write the out-parameter**, so `tzh_timecnt` / `offset` / `isDst` are all old values on the stack. The attack is direct: take one legal
TZif (50 bytes), truncate it byte by byte into 0..49 bytes, and feed each once.

Result: **the blocks truncated to 45/46/47 bytes were accepted as a legal time zone**, and `GetRawOffset` answers `971331584 ms`. The same input
run a second time answers `40448000 ms` — **the same input, two different answers**. That is the evidence that "what was read is memory nobody wrote".
(At 44 bytes it happens to be stopped by the 0/1 check of `isDst`. At 49 bytes only the one byte of the abbr index is missing, and that one is a `skip`, not a read,
and Java accepts it the same way.)

The fix: the six reads are changed to `FAIL_RETURN`. Not reading far enough answers `E_IO_EXCEPTION`, and takes the path "this tzdata file is invalid"
(equivalent to Android throwing `IndexOutOfBoundsException` and then `ZoneInfoDB` judging it invalid).

**The check**: `testZoneInfo` 19 → 20 cases. The attack case feeds every truncation once, and writes down the only boundary allowed to pass
(only the one byte that is skipped is missing), so if the implementation later falls back to "not looking at the return code", what goes red is the kinds 45..48.

**Two conjectures that were rejected (recorded, to save time next time)**:

- **the shift of a hexadecimal floating point**: `(1LL << num) - 1` in `DiscardTrailingBits`, and
  `mMantissa <<= desiredWidth - bitLength` in `FitMantissaInDesiredWidth`. `num` is derived from the exponent, and looks as if it can reach the order of 10^9 (a negative shift is UB,
  and on x86 it takes effect as mod 64 → it would mask out a non-zero mantissa). **The actual code has a guard**: in `ParseMantissa`,
  `mExponent <= MIN_EXPONENT` (-1022) does `SetZero()` early, and `>= MAX_EXPONENT` does `SetInfinity()` early,
  so by the time those two functions are entered the shift amount can only be a few dozen. Swept with 9 mantissas × 64 extreme exponents, **not one wrong value**.
  The check left behind is `testDouble` 20 → 21 cases (`AHexadecimalLiteralWithAnExponentAtTheEnds`, 6 lines of Java reference values:
  underflow answers 0, overflow answers Infinity, and `0x1p-1074` is the smallest subnormal).
- **a negative offset of a tzdata index**: `mByteOffsets[i] = value + dataOffset` can overflow or be negative, but downstream
  `CheckReadBounds` explicitly rejects `position < 0` and `position + byteCount < 0` (an overflow that wraps to a negative is blocked too),
  so it cannot read outside the mapped area. **Not a defect.** Only the read-first-then-check of `idBytes[len]` in `ReadIndex` is filed as low risk.

**Regression**: the full suite, 243 binaries / 242 passed / 0 failed / 8 skipped / **3843 cases, zero failures**.

### 6.203 `RandomAccessFile` compared against Java for the whole run: hitting the 65535 of `WriteUTF` (B184, 2026-11-03)

This class has 640 lines of implementation, and before this only 10 cases, and not one of them had been compared with Java line by line. This batch takes reference values for the whole run and for
the boundaries and compares them (`/home/xilong/hd8t/tmp/jprobe/RAF.java` 30 lines, `RAF2.java` 15 lines),
`testRandomAccessFile` 10 → **13 cases**.

**The whole run** (`WhatJavaAnswersOfARunOverAFileAtAPlace`) covers: reading the file-head position, `length` after a write and after
shrinking / growing, a read at the end answering -1, `read(b,0,0)` answering 0, the 0 bytes read after growing, `readInt` on the grown part
reading out `0x41000000`, the write-read round trip of seven primitive types (big-endian, two's complement), `writeBytes`/`writeChars`/`writeUTF`
and their reads, `skipBytes` stopping at the end once past it, `readFully` at the end answering `EOFException` with the position stopped at the end,
and asking again after close answering `IOException`. **All 30 lines are the same as Java.**

**The boundary run** (`WhatJavaAnswersOfTheEdgesOfAFileAtAPlace`) covers: the four out-of-bounds windows of `read`, the out-of-bounds window of `write`,
the out-of-bounds window of `readFully` (`IndexOutOfBoundsException` in every case, **and judged before EOF**),
a boolean that reads any byte other than zero as true, padding zeros in front when a byte is written past the end, `writeUTF` too long, and a second `close`.
Of the 15 lines, **14 are the same and 1 differs — that is the defect below**.

**B184: `WriteUTF` does not look at 65535.** When the modified UTF-8 of the text exceeds 65535 bytes, the length is stuffed into only two bytes,
`(count >> 8) & 0xFF` and `count & 0xFF`. The high bits are truncated, but it writes anyway and answers NOERROR — the file head says a
much shorter length, and what is read back is not what was written in. Java throws `UTFDataFormatException`, and **`DataOutputStream::EncodeUTF` in the same tree
already judges this sentence**. `RandomAccessFile::WriteUTF` is a copy of it, and does not have it.
The fix: after `count` is computed, add the same check. Past it, answer `E_UTF_DATA_FORMAT_EXCEPTION` and write not a single byte;
the cdl comment adds "do not write half of it". The check also pins the boundary of the length: **65535 bytes are written as they are and read back as they are**. After the rejection,
`Length` is still 0 and the position has not moved. Comparison before the change: only the line `writeUTF.too.long` was red (it answered `!0`).

**Two known differences, recorded as they are, and not entered in the table** (asked on their own, asserted on their own, and the comment writes down Java's answer):

- **jumping backward**: `SkipBytes(-1)` answers 0 in Java (`DataInput.skipBytes`: a negative skips not a single byte). This side, by
  `IRandomAccessFile.cdl`, answers `E_ILLEGAL_ARGUMENT_EXCEPTION` and does not move.
- **a negative position and a negative length**: `Seek(-1)` and `SetLength(-1)` both answer `IOException` in Java ("Negative seek offset").
  This side, by the contract, answers `E_ILLEGAL_ARGUMENT_EXCEPTION`, and asserts "after the rejection, the position / length has not changed".

**Regression**: the full suite, 243 binaries / 242 passed / 0 failed / 8 skipped / **3841 cases, zero failures**.

### 6.202 `File.delete` must delete even when not asked "was it deleted" (B183, 2026-11-03)

After B182 fixed `AbstractMap::Remove` and the two views of `Hashtable`, the rule "an optional out-parameter is treated as required" was
gone through once in the contract: wherever the question is `[out] ... = nullptr`, the implementation was checked one by one for `VALIDATE_NOT_NULL`.
The two places left are both on `Delete`, and they are **two layers of the same chain**: `File::Delete` and, under it,
`UnixFileSystem::Delete`.

The default of `IFile::Delete([out] Boolean* succeeded = nullptr)` is "it is allowed not to ask", but the implementation, as soon as it enters,
`VALIDATE_NOT_NULL(succeeded)` and answers `E_POINTER_NULL_EXCEPTION` (0x80000012) — **and the file is not deleted either**.
A caller who only wants "deleted", and does not want that Boolean, gets "not deleted".

What is more worth recording than the defect itself is that stretch of comment in the cdl: at the time it wrote this into the contract as part of it —
"The declaration gives succeeded a null default, but the implementation refuses a null out
parameter, so the answer must always be collected". **The contract and the implementation disagree, and that was written up as a description of the implementation**,
so a person who later reads the contract sees a sentence "the answer must be collected", and not "there is a hole here".

**The fix**: both places are changed to compute into a local `Boolean removed` first, and write it back only when asked; the cdl comment is changed to "whether you ask does not affect whether the deletion happens".

**The check**: `testFile` 19 → **20 cases** (`AFileIsDeletedWithoutAskingWhetherItWas`: build a temporary file named with `getpid()`,
`Delete(nullptr)` answers NOERROR, and then `Exists` is false; deleting once more answers NOERROR the same way — being gone
is also "answered", not "rejected"). **Comparison before the change**: three places red (0x80000012, the file still there, and the second time rejected the same way).

**Regression**: the full suite, 243 binaries / 242 passed / 0 failed / 8 skipped / **3838 cases, zero failures**. This batch touched a public
`.cdl` (comments only), so it was run with a whole-tree rebuild — to confirm that a comment does not change metadata or the ABI.

### 6.201 An optional out-parameter treated as required: `AbstractMap::Remove` and the two views of `Hashtable` (B182, 2026-11-03)

Following B181 (throwing away, in `AbstractCollection`, the answer of "taking it away was rejected") along the same line, what was reached is another shape:
**the contract writes an optional out-parameter, and the implementation demands it as soon as it enters**.

`IMap::Remove` declares `[out] IInterface** prevValue = nullptr`, and `ICollection::Remove` declares
`[out] Boolean* changed = nullptr` — the default is "it is allowed not to ask". Three places do not see it that way:

- `AbstractMap::Remove`, as soon as it enters, `VALIDATE_NOT_NULL(prevValue)`, and answers `E_POINTER_NULL_EXCEPTION`
  (0x80000012, one layer below NPE). A caller who only wants "deleted", and does not want that value, is rejected as a whole, **and the thing is not deleted either**.
  Yet this file has, right after it, a branch `if (nullptr != prevValue)`, which was written as optional to begin with (that check is dead code).
- `Hashtable::KeySet::Remove` is the same shape (`VALIDATE_NOT_NULL(contained)`), and it throws away
  the ECode of `mOwner->Remove(obj, &prevValue)` and takes `prevValue != nullptr` as the answer — an empty key therefore answers
  false, while Java's `Hashtable.keySet().remove(null)` answers `NullPointerException`.
- `Hashtable::EntrySet::Remove` is also `VALIDATE_NOT_NULL(changed)`, and all three branches write `*changed` unconditionally.

Every other implementation in the tree is `if (nullptr != prevValue)` / `if (nullptr != contained)`
(`HashMap::Remove` and `HashMap::KeySet::Remove` are) — "its own people disagree" is once again the fastest clue.

**Reference oracle** (the local JDK 17): `EM.java` — `Collections.emptyMap().remove("A")` answers null and does not throw, `clear` passes,
and `put` answers UOE; `HT.java` — `keySet().remove(k)` is true, a missing key is false, and `null` answers NPE;
`entrySet().remove(null)` answers **false and does not throw**, `remove(entry)` answers true, and `remove("k")` answers false.

**The check**: `testCollections` 71 → **72 cases** (`TestRemovingFromTheEmptyMapIsAnswered`),
`testHashtable` 36 → **37 cases** (`WhatTakingAPairOutThroughAViewIsAnswered`, pinning all six Java facts above).
**Comparison before the change**: the Collections one is red on `Remove(key, nullptr)` (answers 0x80000012, and the table did not move); the Hashtable one
is **red in four places** (an empty flag is rejected, size is still 1, an empty key does not answer NPE, and deleting a pair is rejected the same way). After restoring, 72/72 and 37/37.

**Taken in with the same batch**: the answer of `it->Remove()` in `AbstractMap::Remove` is also caught (the same family as B181: a walk that refuses to take it away
should make the whole `remove` fail, rather than answering "deleted").

**Regression**: the full suite, 243 binaries / 242 passed / 0 failed / 8 skipped / **3837 cases, zero failures**.

### 6.200 `removeAll` / `retainAll` of `AbstractCollection`: throwing away the answer of "take it away" (B181, 2026-11-03)

This batch did not go pick another narrow class. It starts from the **shared base class**: `AbstractCollection` holds up a dozen-odd sets and queues,
and one deviation travels all the way down. Three kinds of methods in the same file were already `FAIL_RETURN(it->Remove())` (the single-element
`Remove`, `Clear`, `ToString`). Only `RemoveAll` and `RetainAll` were still throwing it away — "its own people disagree"
is once again the fastest clue.

**The fault**: `RemoveAll` / `RetainAll` walk their own walk once, call `it->Remove()` for each named element, throw
its ECode away, and set `modified` true directly. A walk that does not hand over the "take it away" side (the
fixed-length list of `Arrays::AsList` is one) is therefore answered as "none of the ones you named are there anymore", while they are all still in place, and `changed` is still true. Java's
`AbstractCollection.removeAll/retainAll` lets `it.remove()` throw, so a fixed-length list answers
`UnsupportedOperationException`.

**Reference oracle**: `/home/xilong/hd8t/tmp/jprobe/RA2.java` (the local JDK 17), 11 questions — a fixed-length list's
`removeAll(one that names something)`, `removeAll(self)`, and four kinds of `retainAll` are `UnsupportedOperationException`
in every case, and the contents do not move; `removeAll(one that names nothing)`, `removeAll(empty)`, and `retainAll(self)` answer false
(`retainAll(self)` does not throw, because every element is in `c`, and `it.remove()` is never walked).

**The check**: the Java reference-value table of `testArrays` (`WhatJavaAnswersToEachOfTheseRunsOverAListMadeOfAnArray`)
goes from 21 lines to **30 lines**, adding the two actions `ra:` / `rt:`. **Comparison before the change**: **6 of nine lines red** (the old implementation answered
true, and size was still 3). After restoring, `testArrays` 55/55.

**Four places of the same family taken in together** (none of them is the one observable this time, but they should not be left): `ContainsAll` throws away the answer of `Contains`;
two `ToArray` and two `FinishToArray` throw away the answers of `HasNext` / `Next` (of which
`Boolean hasNext;` is read without ever having been written, and what is read is the residue on the stack); the `FinishToArray` with an iid does `obj->Probe(iid)` directly on an empty element,
while the other overload already has `(nullptr == obj) ? nullptr : ...`.

**Regression**: the full suite, 243 binaries / 242 passed / 0 failed / 8 skipped / **3835 cases, zero failures**.
`AbstractCollection` is a shared base class. `removeAll` / `retainAll` of `HashSet` / `ArrayList` / the queues
were all rerun in this round.

### 6.199 The pipe-stream family: `PipedInputStream` / `PipedOutputStream` / `PipedReader` / `PipedWriter` (2026-11-03, 16 cases in a new directory)

io has never had pipes: one thread writes, another thread reads, and they hand off through a ring buffer. This batch fills in, following
the four pipe classes of libcore/ojluni java/io — two interfaces (one at each end, adding only `Connect`) and four
coclasses, a byte pair and a character pair.

The criteria all come from reference values measured by a local JVM probe (`/home/xilong/hd8t/tmp/jprobe/PP.java`). The few
asymmetries are shapes of java.io itself, pinned one by one:

- **a pipe that was never connected**: a read answers E_IO_EXCEPTION ("Pipe not connected"); the byte-write pair looks at whether it is connected
  before it looks at the window, so `write(b, 0, 0)` is rejected too, while the read side **looks at the window first**, and `read(b, 0, 0)` answers 0;
  the character pair is the opposite (the state check is first, and `read(c, 0, 0)` is rejected too).
- **available does not look at the state**: a pipe that was never connected, and a pipe that is closed, both answer 0 and NOERROR. This is the writing of java.io.
- **the write end closed**: what is inside is read out first, and then it answers "at the end" (-1) again and again; a write after that answers "Pipe closed".
  **The read end closed**: a write and a read after that are both rejected; `read(b, 0, 0)` is still 0 (the window check is first);
  `Flush` of the byte pair does not reject (it only wakes people up, and java.io does not check), and **the character pair rejects** (Flush of PipedWriter checks
  closed) — the two pairs differ here.
- **rejection of connecting**: if either end is already connected, a Connect in either direction answers E_IO_EXCEPTION
  ("Already connected"); **the character pair** also rejects "the read end is already closed" and "the write end is already closed" ("Pipe closed"),
  and **the byte pair** connects anyway (close is discovered only at the first write) — java.io is written that way.
- **a dead end**: the write-end thread writes one byte and leaves, without closing — what is inside is read out as usual, and then it answers
  "Write end dead"; the read-end thread reads one and leaves, without closing — a write after that answers "Read end dead"; a waiting read end
  that meets a dead write end waits two full rounds (one second each) and answers "Pipe broken", and **does not wait forever**. The end's thread is recognized through
  `IThread::IsAlive`, the same question as Java's `Thread.isAlive()`.

Two deviations recorded as they are: Java's wait can be broken by `interrupt` (that Android copy answers
InterruptedIOException). The wait on this side is not woken by `IThread::Interrupt`, and there is no corresponding ECode,
so the wait loop has no interrupt question; the six IOException texts of java.io are all the same
E_IO_EXCEPTION on this side, and the text is written in the comments.

The implementation follows Java's structure: the state (the ring buffer, in/out, the four flags, and the thread at each end) is all on **the read end**. The write end holds
an interface reference to the read end (an AutoPtr keeps it alive) and walks its internal methods (`Receive` / `ReceivedLast` / `KickWaiters`,
not on the CDL); waiting uses `std::condition_variable_any` plus one second at a time, and notify_all corresponds to
Java's notifyAll; the lock is `std::recursive_mutex` (a read window has to ask `Read()` for one first).

16 cases (new directory `test/libcore/como/io/piped`, `PipedTest.*`): a pipe that was never connected, the constructor rejecting
0 / a negative, connecting both ways and the four rejections, a byte round trip and EOF, the cleanup of a closed read end, an out-of-window, the same batch of
shapes for the character pair, and three dead ends (including the one "waiting beside one that dies", 4 seconds). The multithreaded cases all use a `como::core::Thread`
subclass (**after construction, call `Constructor()` before `Start()`**. Forgetting that, Start hangs on the spot, and one round was run for nothing).

8 mutation groups (`/home/xilong/hd8t/tmp/gb200/mut199.py`) all turned red: a read that was never connected is not rejected, closing the write end
does not take effect, closing the read end does not take effect, the ring buffer does not wrap, a repeated connect is let through, the character pair lets a connect to an already-closed read end through,
the "Pipe broken" detection is removed (it turns red on that last case; after it is removed, it "runs forever"), and the available count is reversed.
One group was green in the first version — "a dead end that is waiting" was already hit by the check at the entrance, and nobody walked the sentence in the wait loop.
It turned red only after `AReaderWaitingBesideAWriterThatDiesIsLetOut` was added (another confirmation of batch 34, "one spec line is enough to turn
one mutation group from green to red").

### 6.198 Closing out the allocation audit: 9 → 0 (2026-11-02/03)

§6.197 stopped at 9 places (numeric returns). This batch finishes the last 9, and **the audit count goes to zero** — but "going to zero" does not mean "a check was added to all of them".
It means "**every place was either checked, or it is written why it is not checked**". The way: add a stretch of
`// audited: …` comment at a site that is "written down". **The audit script skips a site that carries this mark**, so what the count means now is "**what nobody has looked at yet**".

**One place removes the allocation entirely (better than adding a check)**: the `Array<Integer> styles(2)` in `SimpleDateFormat::ParseWeekday`
holds **two constants**. After changing it to a stack array `const Integer styles[2] = { LONG, SHORT }`, **there is no allocation at all**,
and there is no such thing as "it could not be made". **This is the cleanest place of this batch.**

**One place returns data, not an error code**: the `Integer` return of `JapaneseImperialCalendar::ComputeFields` is **the field mask already computed**.
No bit of it means "nothing was computed" — so it cannot answer `E_OUT_OF_MEMORY_ERROR` (that would be taken as a mask).
Written in place.

**Seven places have no failure channel** (`SecureRandom::Next`, the three arrays of `AttributedString::EnsureRunBreak`, the `rem(1)` of the two
`GetFixedDate`, and the `rd` of `FDBigInteger::MultDiffMe`): their return value **is the answer itself** (a random number,
a running index, a day count, a difference). **Making up a number is worse than crashing** — a random number made up as 0 is a security hole, and a day count made up as -1 is a legal date.
So every place has a comment written in place: *"what it returns is the answer itself, so it has no way to say that nothing
could be made; an allocation failure here is fatal to the process, and answering a number of its own would
be answering a wrong answer."*

**This change to the audit's measure is itself worth recording**: an audit that **always goes to zero** is a useless audit; add an "already audited" mark, and let the script report only
**what has not been looked at**, and only then does the count match the facts. By the same token, the earlier practice of "answering some value just to make the count smaller" is **a fake close-out**.

**One jitter, filed**: the first time this batch ran the full suite, `bug_hunting/zeromq/testBugHuntZeroMQ` reported 10 passed / 2 failed;
**run alone, both times were 11/11**, and **rerunning the full suite was all green** — it is **timing jitter** of the ZeroMQ cases, and has nothing to do with this batch's changes. **Recorded so that
next time the jitter is not taken as a regression**.

### 6.197 The third batch of the allocation audit: 42 → 9 (2026-11-02)

§6.196 stopped at 42 places, on the ground that "a return type that is not `ECode` has to have its semantics settled first". This batch **settled every one that can be settled**, down to **9 places**:

**Rules settled by return type (written into the script `fix_alloc_types.py`, and also this batch's measure of judgment)**:

| What the function returns | What it answers when it cannot be made | Ground |
|---|---|---|
| `ECode` | `E_OUT_OF_MEMORY_ERROR` | this side already has this code |
| `void` | `return;` (stop in place, and do not write into an empty array) | `void` has no answer to give, and the only thing that can be done is "do not write" |
| `String` | `return String("");` | an empty text is this side's representation of "none" |
| `Array<T>` | `return <that array>;` (hand back the one that was not made) | the caller asks `IsNull()` and knows |
| `AutoPtr<T>` / pointer | `return nullptr;` | the same as above |
| `bool` | `return false;` | "it was not read" |
| `Integer` / `Long` | **left alone** | the same number means different things in different functions (an index? a day count? a random number?), and **cannot be decided by one rule** |

**Two heuristic misjudgments, both caught by the compiler** (filed):
1. `AKeySet::ToArray` of `CSelector.cpp` is an **inline definition inside the class**. It was taken as `void` and written `return;`, and the compiler reported
   "return-statement with no value, in function returning ECode" — changed to `return E_OUT_OF_MEMORY_ERROR;`;
2. `static Array<String> CreateWtb()` of `Date.cpp` was found upward as **another function** (`AutoPtr<IBaseCalendar>
   Date::GetGcal`), taken as `AutoPtr`, and written `return nullptr;`. The compiler reported "could not convert nullptr to
   Array<String>" — changed to `return strArr;`.
   The same kind also appears in the two inline `Read`/`Write` of `Channels.cpp` (written as `return nullptr;`).

**9 places remain**, all numeric returns, and **each one first has to settle "what this number stands for in its own context"**:

| File | Function | Variable |
|---|---|---|
| `security/SecureRandom.cpp:217` | `SecureRandom::Next` | `b` |
| `text/SimpleDateFormat.cpp:1900` | `ParseWeekday` | `styles` |
| `text/AttributedString.cpp:569/571/572` | `EnsureRunBreak` | three `new…` |
| `util/JapaneseImperialCalendar.cpp:1554` | `ComputeFields` | `mZoneOffsets` |
| `util/GregorianCalendar.cpp:2246` / `util/JapaneseImperialCalendar.cpp:1990` | `GetFixedDate` | `rem` |
| `misc/FDBigInteger.cpp:1100` | `MultDiffMe` | `rd` |

For example, what `ParseWeekday` answers is an **index** (`-1` is "there is no such weekday", and it happens to be usable), while `-1` of `GetFixedDate` is itself
a legal date value — **these two places cannot use the same answer**. Left for the next batch.

**Verification**: the full set, 253 binaries / 3886 cases, all green (this batch touched many files, and green says the normal path was not broken). **Same as §6.193**:
there is no mutation to do. It rests on reading the code + compiling + a full-set regression.



### 6.196 Second batch of the allocation audit: 124 → 42 (2026-11-02)

§6.194 recorded "115 places left". This batch filled them in bulk by script, according to the return type of the function each place sits in, down to **42 places** (the full set, 253 binaries / 3886 cases, is still all green, which shows the change did not break the normal path).

**The two densest files are already cleared to zero**:
- **`math/Logical.cpp` 19/19**: every place is inside an `ECode` function, and the shape is the same (`Array<Integer> resDigits(len)` immediately followed by `resDigits[i] = …`). What was added in every case is `if (resDigits.IsNull()) return E_OUT_OF_MEMORY_ERROR;`;
- **`util/Formatter.cpp` 10/10**: likewise, all of them are inside `ECode` functions such as `CheckFloat`.

**The rule for the bulk fill** (`/home/xilong/hd8t/tmp/gb140/fix_alloc_auto.py`): find a place that "writes into it right after making it" → walk up to the **function definition** it sits in → if the return type is `ECode`, insert a three-line check; anything that is not `ECode` is **skipped and listed in every case**, because "what this function answers when it cannot make one" is decided by the semantics and cannot be guessed by the script.

**Two pits the script itself stepped in (both on record)**:
1. **A local-variable declaration was taken as a function signature**: the first version searched for "the nearest `type name(`". An **indented local declaration** such as `Array<Integer> resDigits(…)` was taken as the function head, reported "returns Array<Integer>", and skipped 12 places. **A function definition is at column 0 and the name contains `::`**. Only with those two conditions added was it right.
2. **Nested namespaces were not counted**: `ECode Formatter::FormatSpecifier::CheckFloat(` has **two** `::` segments. The first version's regex recognized only one, so all 10 places in `Formatter.cpp` were skipped (reported `None`). After changing it to `(?:name::)+name`, the 10 places went through in one pass.

**Where the remaining 42 places sit**: `core` 4, `io/ch` 5, `math` 5, `text` 8, `util` 10, `libcore/icu`+`util` 6, other 4.
**Every one of them sits in a function whose return type is not `ECode`**: `void` (`BigInteger`, `DecimalFormatSymbols`,
`ConcurrentHashMap`), `Integer`/`Long` (`JapaneseImperialCalendar`, `SecureRandom`, `FDBigInteger`),
`String` (`Helpers`, `LocaleUtils`), `Array<T>` (`ConcurrentLinkedQueue`, `SecureRandom`),
`AutoPtr<IConcurrentMap>` (`SimpleDateFormat`). **Each place first has to decide "what to answer when it cannot make one"**: answer -1? answer an empty string?
answer null and let the caller check? **That is the next batch's work**. It is not settled by adding one `if`.

**Same as §6.193**: this path **has no mutation that can be done** (it needs the allocator to actually fail). It is guaranteed by reading the code and by compilation. What is verified is that "the normal path was not broken" — the full set of 3886 cases plus the affected single tests are all green.

### 6.195 `LineNumberInputStream`: line counting on a byte stream (2026-11-02, new directory, 6 cases)

In `io`, `LineNumberReader` exists, and **the same thing on the byte side does not** — `LineNumberInputStream` had never been implemented. This batch adds it (new directory `linenumberinputstream`, **6 cases**).

**The criterion likewise comes from a JVM probe, and its contract is not the same as `LineNumberReader`'s** — that is exactly why it is measured rather than copied:

| Text | `LineNumberInputStream` (this section) | `LineNumberReader` (§6.188) |
|---|---|---|
| `a\nb\nc` | **2** | **3** (EOF counts the last line) |
| `a\nb\nc\n` | 3 | 3 |
| `a\r\nb` | **1** (the two halves count as one) | 1 |
| `a\rb` (a lone `\r`) | **1** (counts as one) | 0 (this side does not count it) |

So the two contracts are each pinned and each written down: the **stream** is "`\n` counts, `\r` counts, the `\n` of `\r\n` does not count again, the end is not filled in";
the **reader** is "`\n` counts, the end is filled in, a lone `\r` does not count". **Same name, different things. Neither is copied from the other side.**

- **`setLineNumber` replacement**: after setting 100, reading a non-end-of-line byte is still 100, and reading an end of line becomes 101 (the probe agrees).
- **`mark`/`reset` brings back two pieces of state**: the count **and** "whether the previous byte was `\r`" (otherwise, after `\r`, a reset and then reading
  `\n` would be counted a second time).
- **`Skip` reads past and then discards**, so an end of line that is skipped is still counted; when a span is read at once, it goes through `OnRead` byte by byte.
- **One implementation note for the record**: `FilterInputStream`'s constructor is a **C++ constructor** (`FilterInputStream(IInputStream*)`),
  while the cdl `Constructor` is a **method called afterwards** — so this class has a no-argument C++ constructor
  (`FilterInputStream(nullptr)`), and assigns `mIn` inside `Constructor`. It also has no `mLock`. It uses its own
  `std::recursive_mutex` (`Skip` calls `Read`, so it must be reentrant).
- **`Constructor(nullptr)` answers `E_NULL_POINTER_EXCEPTION`**: a counter standing on an empty stream is not a counter.

**6 cases**: reading byte by byte to the end answers 2, and text that ends on an end of line answers 3; `\r\n` counts as one, and a lone `\r` counts as one; reading a span at once and reading byte by byte
give the same result, and the end is not added again; counting continues after `setLineNumber`, and `mark`/`reset` brings the count back; `Skip` across an end of line is also counted;
`nullptr` is refused.

**All 3 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut184.py`): the two halves of `\r\n` each count once, the end fills in the last line,
and `reset` does not bring the count back. The restored baseline is all green (6/6).

### 6.194 A whole-library sweep: `Array<T>(n)` is written into as soon as it is made, and nobody asks whether it succeeded (2026-11-02)

After §6.193 fixed the five places in `RandomAccessFile`, the whole of libcore was **searched once**, as required. The method: a script scans
every `.cpp`/`.h` under `libcore/src`, catches the two spellings "`Array<T> name(n)`" and "`name = Array<T>(n)`",
then excludes three kinds that **are not the problem**: (1) a function declaration (the line ends with `(`); (2) a length of `0` (nobody writes into it); (3) something that, once made, is **handed
straight out** (`return x` / `*out = x`; whether it succeeded is the caller's question). What remains is "**made, then written into, and never asked**".
Finally, look at whether the next 8 lines actually contain `x[i]` / `x.Set(` / `x.GetPayload()`.

**Result: 330 constructions, of which 124 are of this kind**, spread across 41 files:

| Directory | Places | Main files |
|---|---|---|
| `como/core` | 14 | `Class.cpp` 9, `CString.cpp`, `Constructor.cpp`, `Method.cpp`, `ThreadGroup.cpp` 2 |
| `como/io` | 13 | `ch/CFileChannel.cpp` 4, `ch/CPipe.cpp` 3, `Channels.cpp` 2, `File.cpp`, `UnixFileSystem.cpp`, `Writer.cpp`, `ch/CDatagramChannel.cpp` |
| `como/math` | 26 | **`Logical.cpp` 19**, `BigDecimal.cpp` 2, `BigInteger.cpp` 3, `Multiplication.cpp` 2 |
| `como/text` | 13 | `SimpleDateFormat.cpp` 3, `AttributedString.cpp` 3, the rest 1 each |
| `como/util` | 30 | **`Formatter.cpp` 10**, `Calendar.cpp` 4, `JapaneseImperialCalendar.cpp` 3, `BitSet.cpp` 2, `Objects.cpp` 2, the rest 1 each |
| other | 8 | `net/CURI.cpp`, `security/SecureRandom.cpp` 2, `misc/FDBigInteger.cpp` 4, `util/` already listed |

**What this batch fixed is nine places in `como/util` whose criterion is clear and whose return value is definite** (the smallest change, the lowest risk):

- `ArrayList::ToArray` / `LinkedList::ToArray` (**both overloads**) → `E_OUT_OF_MEMORY_ERROR`;
- the temporary array in `Collections::Sort` → the same (on failure **the list is not touched**, consistent with its existing discipline of "either change all of it, or change none of it");
- `BitSet::ToByteArray` / `BitSet::ValueOf` → the same;
- the `uu(6)` in `Properties::WriteComments` → the same;
- `Arrays::ACharAsText` (returns `String`) → if it cannot be made, **answer empty text**;
- `Objects::Hash` (returns `Integer`, both overloads) → if it cannot be made, **answer 0** (a hash is best-effort, and does not throw).

**Verification**: `testArraylist` (34) / `testLinkedList` (65) / `testArrays` (55) / `testBitSet` (30) /
`testCollections` (71) / `testObjects` (2) / `testProperties` (45), **302 cases all green**, plus the full suite.

**Two things recorded as they are**:
1. **This path has no mutation that can be done** — it needs the allocator to actually fail. So it is guaranteed by **reading the code**, not by mutation. What can be verified is only
   that "the normal path was not broken".
2. **The remaining 115 places are not yet fixed** (`core` 14, `io` 13, `math` 26, `text` 13, `util` 21 besides those already fixed, other 8).
   This batch only picked the ones where "the return value is definite and one line can handle it". The 19 places in `math/Logical.cpp` and the 10 places
   in `util/Formatter.cpp` have to be looked at one by one in context (some sit in `void` functions, so "what this function answers when it cannot make one" has to be decided first). **The next batch**.

### 6.193 Array-allocation failure must be checked (2026-11-02, one real problem that was pointed out, sweeping five places)

`RandomAccessFile::ReadWhole` has this line:

```cpp
Array<Byte> room(count - got);
```

**The constructor `Array<T>(n)` can fail** (it returns an empty payload). After that, both `Read(room, …)` and `room[i]` step on empty.
This place was pointed out by a user. I did not find it myself — **recorded here, and so is why a sweep was worth doing**:

- **`ReadWhole` also changed its shape along the way**: one allocation (`Array<Byte> room(count)`), filled into the same block by `got`,
  instead of asking the allocator for "the remaining span" on every round of the loop. The old shape had to handle failure **every time**. Changing it once leaves only one place.
- **The other four places the sweep reached**: `WriteWhole`, `ReadUTF` (the two blocks `rest` and `whole`), `WriteUTF` (`made`),
  `IdentityHashMap::MakeRoom` (`bigger`; along the way `void MakeRoom()` was changed to `ECode MakeRoom()`,
  caught by `FAIL_RETURN` inside `Put`), `IdentityHashMap::ToArray` (`all`),
  `CharArrayWriter` (both constructors, `EnsureRoom` changed to answer `ECode`, `ToCharArray`),
  the constructor of `PushbackReader`, and the buffer of `LineNumberReader::Skip`.
- **Every one of them answers `E_OUT_OF_MEMORY_ERROR`** (a code this side already had). **When growth fails, the container stays as it was**:
  `MakeRoom`/`EnsureRoom` return directly on allocation failure and do not write `mTable`/`mBuf`, so the map/writer stands as it
  did before the call, rather than half new and half old.
- **One thing recorded as it is**: this path **has no mutation that can be done** — what it needs is for the allocator to actually fail, and that cannot be run. So it is guaranteed by **reading the code**
  and by **compile time**, not by mutation. Re-running `testRandomAccessFile` and five other binaries (105 cases in all) all green only shows
  that the normal path was not broken by this change.

**Lesson (written for the next batch)**: on this side, `Array<T>(n)` / `String(...)` and the like are all **constructors that can fail**.
Wherever "a new array is made and then written into", either check `IsNull()`, or use the buffer the caller gave.

### 6.192 `FileWriter` / `FileReader`: character streams on a file (2026-11-02, new directory, 6 cases)

`io` has always had two sets, "byte streams" and "character streams", but **there was no entry that opens a file directly as a character stream** — neither `FileWriter`
nor `FileReader` was implemented. This batch adds them (new directory `filetextstreams`, two suites, **6 cases** in all).

- **What they are**: composed as in Java, `FileWriter` = `FileOutputStream` + the
  `OutputStreamWriter` that "turns characters into bytes", `FileReader` = `FileInputStream` + `InputStreamReader`, and the charset of both is **the process default**.
  So the implementation is only construction: build the stream, hand the stream to the base constructor, **and not one line of read or write logic of its own**.
- **Four constructors of `FileWriter`**: `(path)` (truncate), `(path, append)`, `(IFile*)`, `(IFile*, append)`;
  **two of `FileReader`**: `(path)`, `(IFile*)`.
- **What is not provided** (written in the class comment): a constructor that takes a **bare `FileDescriptor`**. On this side the descriptor stands behind the stream.
  Anyone who wants that path uses the corresponding constructors of the two streams directly.
- **One small pit outside `IMap` (compile time)**: `CFile` is in **`como/io/CFile.h`**, not in `como.io.IFile.h`;
  a case has to `#include "como.io.CFile.h"` before it can take `CFile::New`.
- **No new interface is needed**: neither has a method outside `IWriter`/`IReader`, so cdl only adds two coclass blocks,
  and no new `.cdl` interface file is added (unlike the `PushbackReader` batch, which needed a new interface).

**6 cases** (write 3 + read 3): what is written lands in the file in the default charset, and after `Flush` it is already on disk; without append it is truncated,
and with append it is joined on the end; write and continuation of both `IFile*` constructors; what is read matches the file, and reading to the end answers -1; the read of the `IFile*` constructor;
a missing file answers `E_FILE_NOT_FOUND_EXCEPTION`.

**All 3 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut183.py` and `mut183c.py`): opening for write is changed to append
(the truncate path goes red), reading is switched to `UTF-16` (the contents are garbled), and `IFile* + append` ignores append. The restored baseline is all green (6/6).

**One process note for the record**: `return InputStreamReader::Constructor(in.Get());` **appears once in each** of the two constructors,
so when it is used as a mutation anchor the count is 2 — the anchor is unique only when the two comment lines in front are included as well. **The discipline "if the count is not 1, do not change it"** has
already saved us more than once. This time what it saved was the mutation, not the case.

### 6.191 The primitive-type family of `RandomAccessFile` (2026-11-02, same directory, 10 cases)

The 22 questions that §6.190 said were "the next batch" are filled in: `ReadBoolean/Byte/UnsignedByte/Short/UnsignedShort/Char/Int/Long/
Float/Double/UTF` and the eleven of `Write` (including `WriteBytes`/`WriteChars`). `testRandomAccessFile` 6 → **10 cases**.

- **Big-endian**: a multi-byte value is written and read with **the high part first** (the same as Java's `DataInput`/`DataOutput`); `Float`/`Double`
  are replayed **by bytes** (`memcpy` into an integer of the same width, then written), not converted by numeric value — so `NaN`, `-0.0`, and the like also round-trip as they are.
- **`WriteChar` writes only two bytes** (the same as Java's `char`); `Char` is `char32_t`, **the part above two bytes is not written**,
  and that is written in the comment.
- **`WriteUTF` is written by hand, `ReadUTF` is reused**: `IDataOutputStream` on this side **has no `WriteUTF`** (it exists only on the
  `DataOutputStream` class), so the encoding is written by hand as Java's modified UTF-8 (one/two/three bytes, `\0` written as two bytes,
  a code point above `0xFFFF` written as six bytes by a surrogate pair); decoding **reassembles "length + bytes" into an in-memory stream and hands it to
  `IDataInputStream::ReadUTF`** — that piece is already written and already tested, and is not rewritten.
- **If an integral read does not come out even, answer `E_EOF_EXCEPTION`**, and **what has already been read still counts** (the position stops at the end), consistent with `ReadFully` in §6.190.

**4 cases** (together with the existing 6 cases, 10): seven kinds of value written in and read back, and the four bytes that `WriteInt` lands in the file are checked to be
`01 02 03 04`; the length prefix of `WriteUTF` is two bytes and decoding round-trips (including empty text), and truncated text answers EOF; the byte layout of `WriteBytes`/
`WriteChars` (a char takes two bytes, high part first); three bytes cannot be read out as an int, it answers EOF, and the position stops at the end.

**All 3 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut182.py`): int is read little-endian, int is written little-endian, and the text-length
prefix is written little-endian. The restored baseline is all green (10/10).

**One toolchain note for the record**: **after a method is added to an interface, the generated stubs in the test directory are not regenerated automatically** — my first compile reported straight away
that "`IRandomAccessFile` has no `WriteInt`", and **the old test binary**, carrying the old stubs, ran against the new library and reported that `Close` failed (`-2147417329`,
which was in fact my `E_EOF_EXCEPTION` happening to collide with the old stub's misaligned call). Delete the generated files in the test directory and build again (the `add_custom_command` of `make`
regenerates them).

### 6.190 `RandomAccessFile`: read and write a file by position (2026-11-02, new directory, 6 cases)

The one that was its own item. **This batch does only the byte layer** (`testRandomAccessFile`, 6 cases): `IRandomAccessFile`, 13 questions —
`Read`×2, `ReadFully`, `Write`×3, `GetFilePointer`, `Seek`, `Length`, `SetLength`, `SkipBytes`, `Close`;
coclass `CRandomAccessFile` has only the two modes `("r" | "rw")`. **The primitive-type family** (`ReadInt`/`ReadUTF`/
`WriteDouble` and the other 18 questions) is the surface of `IDataInput`/`IDataOutput`, **the next batch**, written in the class comment and in this section.

- **Read and write by position**: `pread`/`pwrite`, **not** moving the cursor the process shares — when the same file is opened at the same time by another object
  they do not disturb each other; the position lives only in the object's own `mPointer`.
- **The position may pass the end**: after `Seek(10)`, a read answers **-1** (the end). Only writing there stretches the file.
- **`ReadFully` reads the whole span or does not answer the span**: if the end comes first, answer `E_EOF_EXCEPTION`; **the part it has already read still counts, and the position
  stops at the end** (the same as Java) — my first version of the case had this wrong (I thought a failure does not advance). After the correction, the semantics were written into the comment.
- **`SetLength`**: longer truncates (the position is pulled in to the end as well), shorter pads with zeros.
- **Read-only mode**: both write and changing the length answer `E_ILLEGAL_STATE_EXCEPTION`; a mode that is not one of those two answers
  `E_ILLEGAL_ARGUMENT_EXCEPTION`; after close, every question answers `E_IO_EXCEPTION`, and closing again is not an error.

**6 cases**: what was written is at the position, and `Length`/`GetFilePointer` line up; the position moves with reads and writes, and an in-place rewrite moves only one byte;
reading past the end gets -1, and the EOF of `ReadFully` together with "half a read still counts"; truncation and zero-padding, a negative length is refused; all three ways of changing a read-only mode are refused,
and a bad mode is refused; `SkipBytes` is clipped to the end, a negative position and a negative byte count are refused, and after close every question is refused.

**All 3 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut181.py`): a read does not advance the position, the position always answers 0,
and `SetLength` only asks and does not do it. The restored baseline is all green (6/6).

**Three real lessons (all stepped on in this batch, written here so they are not stepped on again)**:
1. **`==` on `String` is not a content comparison**. I wrote `mode == String("r")` to judge the mode, and the result **never held**,
   and `New` answered `E_ILLEGAL_ARGUMENT_EXCEPTION` straight away (`0x80000002`) — it took half a search to locate this line. **On this side, string content is always compared with `Equals`**,
   and `==` is only for comparing handles.
2. **`std::mutex` + nested locking = deadlock**. `ReadFully` holds the lock and calls `Read` (which also locks), and `SkipBytes` holds the lock and calls
   `Length` (which also locks), and the case **hung** (only a `timeout` exposed it). Changed to `std::recursive_mutex`, and the comment says
   why it must be reentrant.
3. **cdl's `[in] Array<Byte>` is generated into C++ as `const Array<Byte>&`** (the same as `Array<Char>`). Writing
   `Array<Byte>` in the header reports that the override does not match.

### 6.189 `PushbackReader`: a reader that can be pushed back (2026-11-02, new directory, 5 cases)

**First, one thing that was looked into and then not done**: the list had planned to "add criteria for `FilterInputStream`/`FilterOutputStream`". Looking it up,
neither **has a coclass** — they are abstract base classes, and harmony's own cases instantiate them through **subclasses** (`MyFilterInputStream`).
The corresponding subclasses on this side are `BufferedInputStream`/`DataInputStream`/`BufferedOutputStream`, **all of which already have test directories**,
so those two base classes are already pinned indirectly; **building another directory on its own would have no way to instantiate them, and would also be a duplicate**. Recorded as it is in this section.
The directory that was built temporarily has been deleted.

**What was added is `PushbackReader`** (it really was missing): `IPushbackReader` (three forms of `Unread`) + the base class + the coclass + five registration places.

- **What was pushed back comes out first**: `Unread` puts characters into the room in front, and `Read` looks at the room before it looks at the reader behind; **the last one pushed back
  is read out first** (pushing `1` then `2` one at a time reads out `2`, then `1`).
- **Pushing back a span keeps the original order**: `Unread(array)` fills the room **from the end toward the head**, so what is read out is `a`, `b` (not `b`, `a`).
- **The room is finite**: pushing again when it is full answers `E_IO_EXCEPTION`, and **what has already been pushed back is not affected**; constructing with `0` answers
  `E_ILLEGAL_ARGUMENT_EXCEPTION`.
- **Both read and skip go through the room first**: `Read(array)` first moves what is in the room, then asks the reader behind for **the rest**; `Skip` likewise first steps over
  what is in the room.
- **mark is not supported**: `IsMarkSupported` is false, and `Mark`/`Reset` answer `E_IO_EXCEPTION` (Java likewise: the room in front
  is not the reader's, and must not be marked).
- **Close**: after it is closed, both read and pushback answer `E_IO_EXCEPTION`, and closing again is not an error.

**5 cases**: read one, push it back, read again, and what is behind is still there; a span pushed back comes out in the original order, and single pushes come out in reverse order; a full room is refused and what was already pushed
is not affected, and a room of 0 is refused; `Read(array)` does the room first and then the reader, and `Skip` does the same; `Mark`/`Reset` are refused,
`IsReady` can see what is in the room, and after close every question is refused.

**All 3 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut180.py`): what is in the room is not read (it always asks the one behind),
pushback does not put it in, and a span pushed back is filled in **forward order** (what is read out is then reversed). The restored baseline is all green (5/5).

**One generated-signature note for the record**: cdl writes `[in] Array<Char> buffer`, and what is generated into C++ is
**`const Array<Char>&`** (an in-parameter array is always a const reference). Writing `Array<Char>` in the header reports that the override does not match.

### 6.188 `LineNumberReader`: counting lines (2026-11-02, new directory `linenumberreader`, 6 cases)

The next one named in the §6.187 report. **Added**: `ILineNumberReader` (`GetLineNumber`/`SetLineNumber`) + an implementation that inherits
`BufferedReader` + the coclass + five registration places.

**The criterion comes from a JVM probe, not from a guess**. `LineNumberReader` was dotted character by character, and three things were measured:

| Text | Count while reading character by character | Final value when the read is done |
|---|---|---|
| `a\nb\nc` | 0 →(\n) 1 → 1 →(\n) 2 → 2 | **3** |
| `a\nb\nc\n` | the same, all the way to 3 | 3 |
| `a\r\nb` | 0 →(\r) 0 →(\n) 1 → 1 | **2** |
| `a\rb` | 0 →(\r) **1** → 1 | 2 |

From that, the contract on this side is fixed: **an end of line is `\n`** (both `\r\n` and `\n` count only once); **when the last line has no end of line, reaching the end still
counts it** (`a\nb\nc` answers 3, not 2); **a lone `\r` does not count as an end of line** — this one **differs from Java** (Java counts it once),
and the reason is written in the cdl and in the header: the text this side reads has ends of line that are `\n` and `\r\n`, and a lone `\r` is content. After `SetLineNumber`,
reading again counts onward from a number (the probe: set 100 and read one more line → 101); `Mark`/`Reset` **brings the count back as well** (confirmed by the probe).

- **Both `Read` and `Read(array)` count**: reading a single character to `\n` adds one; a span read in at once counts how many `\n` it contains.
- **`ReadLine` adds one per line**; `Skip` **reads past** and then discards (so an end of line is still counted).

**6 cases**: reading character by character to the end answers 3, and text that ends on an end of line answers 3; a lone `\r` answers 1 (the difference from Java is pinned), and `\r\n` is the same as `\n`;
when a span is read at once, both the ends of line inside the span are counted and the last line is filled in at the end; `ReadLine` of three lines answers 3, and reading again answers empty and does not increase;
`SetLineNumber` continues the count, `Mark`/`Reset` brings the count back, and `Skip` skips only one character; after close, a read is refused but **the count can still be asked**.

**All 3 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut179.py`): the line at the end is not counted, ends of line are not counted, and `Reset` does not bring
the count back. The restored baseline is all green (6/6).

**One pit in cdl**: the parameter name of a coclass constructor cannot be **`in`** — it is a keyword of cdl, and the parser reports
`Parameter name is expected`; changing it to `source` passed on the first try.

### 6.187 `CharArrayWriter`: characters accumulate in an array that grows (2026-11-02, new directory `chararraywriter`, 5 cases)

The second one named in the §6.186 report. **Added**: `ICharArrayWriter` (a cdl interface, four questions `ToCharArray`/`Size`/`Reset`/`ToString`)
+ `CharArrayWriter` (the base class) + `CCharArrayWriter` (the coclass) + the implementation + five registration places (the interface cdl, the coclass block,
the source file, the generated source, `COMO_OBJECT_IMPL`).

- **Semantics**: what is written accumulates in the array, `Size` answers how many have been written, and both `ToString` and `ToCharArray` **do not consume**; `Reset` goes back to the start
  **but keeps the space that has already grown**; what `ToCharArray` hands over is **a copy** (later writes do not change it).
- **The way it grows**: `EnsureRoom` doubles as needed (initial value 32, or whatever the constructor was given), and writing 100 characters one at a time does not grow on every write either.
- **`Flush` and `Close` are both no-ops**, and **writing is still possible after close** — that is how Java treats a writer whose "characters are all in hand".

**5 cases**: a single character + a span written together, and `Size`/`ToCharArray`/`ToString` agree; the array handed over is a copy (writing again afterwards
does not change it), and after `Reset` it is empty and writing again keeps only the new contents; 100 characters past the initial space, and 50 at a time, are both complete; four groups of out-of-bounds
(two each for the array and the string) + `len==0` does not count as a write + a negative constructed space is refused; after `Flush`/`Close` the contents are still there, and writing is still possible after close.

**All 3 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut178.py`): `ToCharArray` hands over the internal buffer directly (not a copy),
`Reset` clears nothing, and `Write(array, off, len)` does not look at the bounds. The restored baseline is all green (5/5).

**Four things stepped on in this batch, all on record**:
1. **The cdl block was inserted in the wrong place**: I put `coclass CCharArrayWriter`, together with its `[version]`, between the **attribute block and the `coclass` line** of `CStringWriter`,
   and the parser reported `[ is not expected when ParseDeclarationWithAttributes`.
   It was later changed to be appended before the two namespace closings at the end of the file, and it passed on the first try. **Lesson: when inserting a block into cdl, the anchor must be "the end of the whole block",
   not the `coclass` line itself.**
2. **`COMO_INTERFACE_IMPL_2(CharArrayWriter, Writer, IWriter, ICharArrayWriter)` is a duplicate slot**: the base class
   `Writer` already implements `IWriter`. Changed to `IMPL_1(..., ICharArrayWriter)` (consistent with `StringWriter`).
3. **The real segmentation fault was "the base constructor was not called"**: the lock `mLock` of `Writer` is set to `this` by `Writer::Constructor()`,
   and both of my constructors missed it, so `AutoLock(mLock)` dereferenced a null pointer — **aubsan gave the exact stack on the first try**
   (`AutoLock::AutoLock` ← `CharArrayWriter::Write`), and under release all that was seen was a crash in a `non-virtual thunk`.
   **Lesson: for any subclass of `Writer`/`Reader`, the first thing in the constructor is to call the base constructor.**
4. **The out parameter of `ToCharArray` is `Array<Char>**`** (`[out, callee]` is generated to a pointer to a pointer), not `Array<Char>*`.

### 6.186 `SequenceInputStream`: two streams read as one (2026-11-02, new directory `sequenceinputstream`, 5 cases)

The first "implementation missing" named in the §6.185 report. **Implementation added** (`como/io/SequenceInputStream.h` +
`CSequenceInputStream.h` + `SequenceInputStream.cpp`) + the cdl coclass + three registration places.

- **Semantics**: read the first stream until it answers "there is no more" (**the moment it answers -1** it turns to the next one, and closes the first one so it can be dropped —
  Java handles it the same way), and after that reads the second; when both are exhausted, answer -1.
- **`Available`**: answers how much **the one being read** still has, not the sum of the two (the same as Java).
- **`Read(buf, off, len)` crosses the boundary**: it first answers however much the first one gives, and if the first one is already exhausted it **turns to the next one in the same call and keeps filling**,
  rather than first answering -1 and making the caller come again.
- **Close**: after the whole thing is closed, every question it asks of itself answers `E_IO_EXCEPTION`; the two that were joined **are only required to be closed**,
  and whether the close actually holds is their own affair — `Close` of `ByteArrayInputStream` is a **no-op** as in Java, so it can still be read after being closed.
  **I wrote this one wrong in the first version**: the assertion "a joined stream cannot be read after close" went red on the spot. After the correction, the reason was written into the comment.
- **Only two are accepted**: Java also has a constructor of "a stream of one Enumeration". This side **does not have it** — a caller with more than two joins them in pairs,
  and Java's own two-stream form is done the same way.

**5 cases**: reading byte by byte through both, then answering -1; one `Read(buf,...)` first takes the first stream's 3, the next time takes the second stream's 2,
and the time after that -1; `Available` changes with "who is being read" (3 → 2 → 1); after close all three questions are refused, and closing again is not an error; both
`nullptr` places are refused.

**All 3 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut176.py`, `mut177.py`): the first stream does not turn when it is finished,
`Read(buf,...)` does not cross the boundary, and `Available` asks **the last** one rather than the one being read. The restored baseline is all green (5/5).

**The four things this batch stepped on, registered (all on record)**: (1) the coclass needs `COMO_OBJECT_IMPL` into `io.cpp`; (2) the `_como_io_CSequenceInputStream.cpp` generated by cdlc
has to be registered **by hand** into `libcore/src/CMakeLists.txt` (that one is a **list**,
not a glob, and a new coclass is not picked up automatically); (3) the class declaration **must not also write** `, public IInputStream` (the base class
`InputStream` already implements it, and it would report an ambiguous base); (4) the source file of `SequenceInputStream` has to be registered into
`libcore/src/como/io/CMakeLists.txt`.

### 6.185 Two readers whose "characters are all in hand": the criteria filled in (2026-11-02, new directory `inhandreaders`, 8 cases)

`StringReader` and `CharArrayReader` **have had implementations all along, and zero tests** (about 180 lines each, both the standard Reader surface:
`Read(single character)`/`Read(buffer, off, len)`/`Skip`/`IsReady`/`IsMarkSupported`/`Mark`/`Reset`/`Close`).
New directory `test/libcore/como/io/inhandreaders` (one binary, two suites, because the two are two sources of the same contract).

- **Read**: reading one by one to the end answers **-1**; `Read(buf, off, len)` fills only **what is actually there**, and the position is counted from `off`; `len == 0`
  answers **0** (not -1); an out-of-bounds `off/len` is refused first (`E_INDEX_OUT_OF_BOUNDS_EXCEPTION`) **before any talk of reading**.
- **Skip**: `Skip` answers the number **actually skipped** (clipped at the bound); **a negative answers 0** (the same as Java).
- **Mark**: `IsMarkSupported` is true; `Mark` notes the position, and `Reset` goes back to it; **`Mark(negative)` answers
  `E_ILLEGAL_ARGUMENT_EXCEPTION`** (Java's IllegalArgumentException).
- **Close**: after it is closed, `Read`/`IsReady`/`Reset`/`Skip` all answer `E_IO_EXCEPTION`, and **closing again is not an error**.
- **Two places of `CharArrayReader` noted in particular**: the `length` of `Constructor(buf, offset, length)` **past the end of the array
  is not refused** — it only reads up to the end (this is **that implementation's own contract**; the constructor has a long comment on why, and the case judges by it);
  a negative or out-of-range `offset`, and a negative `length`, answer `E_ILLEGAL_ARGUMENT_EXCEPTION`.

**8 cases** (String 5 + CharArray 3): reading one by one, a buffer read and out of bounds, skip and a negative skip, mark and a negative mark, every question after close;
an array read, construction of three kinds of range (including past the end), skip/mark/close.

**All 3 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut175.py` and `mut175c.py`): `Skip` answers straight away "the number it was asked",
`Mark` accepts a negative, and `Close` does not clear (it can still be read after close). The restored baseline is all green (8/8).

**One thing done along the way that had never been done: turn on leak detection and run the newly written components** (before this, aubsan was uniformly `detect_leaks=0`).
`testCollections` (71 cases) under `detect_leaks=1` has **not one leak from code written in this session**
(`IdentityHashMap`/`Timer`/`Scanner`/`ResourceBundle`/each wrapper class). All 6 items in the report are **existing items**:
the worker vector of the ZMQ thread pool, and 5 static `String`s in generated code (`_GLOBAL__sub_I_libcorePub.cpp`,
not released when the process exits). **Conclusion: the new code is right on reference counting**; the 6 items that would have to be touched are the runtime and code generation, and they do not belong
to this batch.

### 6.184 The `ResourceBundle` family: the search directory is given by the caller (2026-11-02, same directory, 2 cases)

§7.19 marked this family as "the loading strategy has to be decided first". This batch **decides the strategy and writes it as code** (`testCollections` 69 → **71 cases**):

- **The decision**: Java looks for a bundle along the **class path**. This side **has no class loader**, so `GetBundle` takes a
  **directory** parameter and looks inside it, in Java's order, for `basename_lang_COUNTRY.properties` → `basename_lang.properties`
  → `basename.properties`; a `.` in the name is a path separator (the same idea as Java's name standing for a package). **This is a decision of this layer,
  not a fact of the format** — if the caller puts the bundle somewhere else, it passes another directory. Both the comment and this section say so.
- **The fallback chain**: the one that hits is the bundle, and the ones in front of it (wider locales), one by one, are its **parents**; `GetString` asks itself first,
  then asks the parents level by level; if none has it, answer `E_MISSING_RESOURCE_EXCEPTION` (this newly added code; see below). `GetString(key, default value)`
  answers the default value when it is not there.
- **`PropertyResourceBundle`**: reads from `.properties` (`CProperties::Load` → `GetProperty`), and has no "read failed" semantics of its own:
  if it cannot be read, it is `nullptr`.
- **One toolchain note for the record**: `E_MISSING_RESOURCE_EXCEPTION` was added in `como/core/Exceptions.cdl`. The value I wrote by hand
  was `0x8001010c`. **The generator assigned `0x8001090e` from its own number range**, and it landed in the **`como::util`** namespace
  (not `como::core`) — it compiles only by following the generated result, `using com::util::...`. **The code value follows generation. What was written by hand is only
  readability**.

**Two cases**: the directory holds `msg.properties`/`msg_zh.properties`/`msg_zh_CN.properties`. When taking `zh_CN`, its own
key answers its own, `greeting` answers zh's, a key that only the base has answers the base along the chain, `ContainsKey` is true or false, a missing one answers the code, one with a default
value answers the default value, and the parent chain has two levels; taking a locale that has no file of its own lands on the base, and `GetParent()` is empty; a name that does not exist
answers empty, and directly reading a file that does not exist also answers empty.

**All 3 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut174.py`): it does not walk the parent chain, Bundles are not linked as parents,
and the name tries only the base (the wide one wins). The restored baseline is all green (71/71).

### 6.183 `Scanner`: split on whitespace, take a number when asked (2026-11-02, same directory, 3 cases)

The first one on §7.19 of "the foundation is in place but the method surface is wide" (`testCollections` 66 → **69 cases**). An ordinary C++ class
(`como/util/Scanner.h` + `Scanner.cpp`, the same method as `Timer`, not through CDL). The source is `IReader`.

- **Tokenization**: what sits between two stretches of whitespace is a token; `HasNext` looks and does not take (it first reads the token into **the slot waiting to be taken**), and `Next` takes it away.
  `NextLine` reads from the current position to the end of the line (neither `\n` nor `\r\n` counts as being in it). **A token waiting to be taken belongs to this line** — so
  after `Next`, what `NextLine` answers is the rest of that line (which may be empty), consistent with Java.
- **Taking a number**: `HasNextInt`/`NextInt`, `HasNextLong`/`NextLong`, `HasNextDouble`/`NextDouble`.
  Parsing goes through the existing `StringUtils::ParseInteger/ParseLong/ParseDouble` (so radix, sign, and precision come from the same place as elsewhere).
  **If it is not a number, answer `E_NUMBER_FORMAT_EXCEPTION`, and the token is not taken** — Java answers `InputMismatchException`
  and does not consume. That consistency is kept.
- **Two differences recorded as they are**: Java's `Scanner` is driven by a **regular expression** (the default delimiter, and the whole set of `hasNext(Pattern)` /
  `useDelimiter`). This side only tokenizes on whitespace. That regex half **is not here** (having it would mean bringing the regex engine in);
  and **it only accepts `IReader`**. It does not wrap an encoding around `IInputStream` itself — choosing the encoding is the caller's affair (the
  factory group of `Channels` is exactly what does that).
- **Implementation detail**: characters are read one at a time as needed (`mHeld` stores the one that was read ahead); text uses `std::string` to accumulate UTF-8 character by character
  and then turn it into a `String` (`Char` is `char32_t`, and `String` has no `+= Char`).

**Three cases**: "1 2.5 hello\nsecond line\n", token by token, `NextLine` after `Next` answers empty, and one more `NextLine`
answers the second line; in "abc 12 7.5", `HasNextInt` is false, `NextInt` answers `E_NUMBER_FORMAT_EXCEPTION` and the token
is still there (the following `Next` gets "abc"), and then both `NextInt` and `NextDouble` hold; on an empty source `HasNext` is false,
`Next`/`NextInt` answer `E_NO_SUCH_ELEMENT_EXCEPTION`, `NextLine` answers an empty line, and after `Close` there is no longer a token.

**All 3 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut173.py`): a token is taken and not consumed, a refusal also eats the token,
and an end of line is not treated as whitespace. The restored baseline is all green (69/69).

### 6.182 `Timer` / `TimerTask`: run when the time comes, and run again by rate or by delay (2026-11-02, same directory, 4 cases)

§7.19 said `Timer` is the only one whose "foundation is in place and that can be finished in one round". This batch finishes it (`testCollections` 62 → **66 cases**).
They are Java **classes**, not interfaces, so they are written as **ordinary C++ classes** the way `Collections` is
(`como/util/Timer.h`, `como/util/TimerTask.h`, `como/util/Timer.cpp`), and they do not go through CDL.

- **The scheduling loop**: one worker thread of `std::thread` plus `mutex`/`condition_variable`; each time it picks the one that "comes due first and
  has not been cancelled and has not finished running", `wait_for` until the time, then **releases the lock** and runs it, then decides the next time by kind:
  **by rate** (`ScheduleAtFixedRate`) adds the period from **the moment this one was due to run**, and a late one does not push the later ones back;
  **by delay** (`Schedule(task, delay, period)`) adds the period from **the moment this one finished running**.
- **Two layers of cancel**: `Task::Cancel()` cancels one task and answers "whether it was originally in the queue"; `Timer::Cancel()` stops the whole
  timer and marks the tasks that have not yet run as cancelled as well. `Purge()` **moves cancelled and finished ones out of the queue and answers the count**.
- **Refusal**: `Schedule(nullptr)` is NPE; delay < 0 is IAE; period <= 0 is IAE; **putting the same task into a second timer**,
  or into a timer that has already been cancelled, answers ISE (Java's `IllegalStateException`).
- **One thing recorded as it is**: the task is held by the caller. The timer does not keep it alive (Java's queue drops the reference after the task has run; this side drops it at
  `Purge` or the next time it looks at the queue). The worker thread is a **process thread**, not a thread of the runtime — the timer only promises that "it will
  run when the time comes". It does not promise where it runs. The reason is written in the comment.

**Four cases**: a one-shot task runs after 60ms and runs only once, it really has not run before it runs, and `ScheduledExecutionTime` is after it was put in;
a repeating task runs ≥3 times, it no longer runs after `Task::Cancel()`, and `Purge()` removes at least one; cancelled first, it never runs, `IsCancelled`
is true, and **after the timer as a whole is cancelled, tasks in the queue are also marked cancelled and can be removed by Purge**; five groups of refusal.

**All 3 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut172.py`): it runs without waiting for the time, a repeating task counts as finished after running once,
and cancelling the timer does not mark the tasks in the queue as cancelled (the third group was **green** in the first round — because the loop itself exits with `mCancelled`,
and marking task by task only affects `Purge`/`IsCancelled`; it turned red only after the two assertions "after cancel, Purge can remove them, and the task's IsCancelled is true"
were added). The restored baseline is all green (66/66).

### 6.181 `IdentityHashMap`: a map that matches by identity rather than by equality (2026-11-02, same directory, 3 cases)

The first one whose whole class was missing. `libcore/inc/como/util/IdentityHashMap.h` + `libcore/src/como/util/IdentityHashMap.cpp`
(on top of `AbstractMap`; `keySet`/`values` are derived by `AbstractMap` from `entrySet`, so only the table + the entry set are written).

- **Semantics**: two keys that are **equal but not the same object** are two pairs; looking up with "a new object of the same contents" answers empty.
  Values are the same (`ContainsValue` is by identity). `Equals` judges by the pair: both halves must be the same object.
- **What identity is in C++**: a pointer (on this side each object has only one handle); **the hash uses the address**
  (`(uintptr_t)>>3 ^ >>11`), the same idea as Java's `System.identityHashCode` taking "where the object sits".
- **The table is flat open addressing**: the key is at an even slot, the value is at the next odd slot, and a collision probes onward; **after a deletion the whole probe chain has to be closed up**
  (`CloseRun`), otherwise a later pair is blocked by the empty slot. Two places agree with Java: the threshold grows at 2/3, and a null key is allowed.

**Three cases**: two objects of the same contents each take one pair, a third query of the same contents answers empty, and putting the same object again takes only one pair and answers the old value back;
`Remove` recognizes only one object, `ContainsValue` is by identity, `Clear`; `entrySet` walked once sees both pairs,
`keySet`/`values` agree in size, and two maps of "the same batch of objects" are equal while "the same contents, different objects" are not equal.

**Three real problems stepped on and fixed while writing this batch (on record)**:
1. **`mTable = bigger;` is a double free**: the **copy assignment of `Array<T>` shares the payload**. The two Arrays each Release
   once on destruction → `malloc(): unaligned tcache chunk detected`. Changed to **rvalue assignment** `std::move(bigger)`
   (`Array` has `operator=(Array&&)`, which transfers ownership).
2. **An `IInterface**` out parameter must `REFCOUNT_ADD`**: after `Remove`/`SetValue` hand the old value out, the slot is cleared at once.
   What is handed out must be **a new reference** — `HashMap::Remove` already has this line. My first version missed it, and aubsan reported
   `heap-use-after-free` (at `ICharSequence::Probe`).
3. **`KeyAt(0)`/`ValueAt(0)` inside `AnEntry`** was a slip (written as members; what it actually has to ask is the owner's
   `KeyAt(mPlace)`/`ValueAt(mPlace)`) — the compiler reported it.

**All 3 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut170.py`): any non-empty key is treated as the key being looked for,
putting the same key twice makes two pairs, and `ContainsValue` looks among the keys. The restored baseline is all green (61/61).

### 6.180 The other four of the checked family: Set / SortedSet / Map / SortedMap (2026-11-02, same directory, 4 cases)

§6.178/§6.179 filled in `Collection` and `List`. This batch finishes them (`testCollections` 54 → **58 cases**):
`CreateCheckedSet`, `CreateCheckedSortedSet`, `CreateCheckedMap` (**one type each for the key and the value**),
`CreateCheckedSortedMap`.

- **`CheckedSet` must declare the whole slot of `ISet` explicitly**: the methods of `ISet` and `ICollection` have **the same name and the same signature**,
  but in C++ multiple inheritance they are **two different pure virtual slots**. Inheriting through the base class **cannot satisfy them** (the compile reports
  "invalid new-expression of abstract class type"). This is the only place in this family that has a pit, and it is on record.
- **`CheckedMap` checks each half on its own**: the key against `mKeyType`, the value against `mValueType`. Either one that does not fit answers
  `E_CLASS_CAST_EXCEPTION`; `PutAll` **checks all of them first and then adds** (the same discipline as `AddAll` in §6.178).
  If one pair in a batch is bad, the whole map is unchanged.
- **A view that is handed out is checked the same way**: `keySet` is a `CheckedSet`, `values` is a `CheckedCollection`,
  and `headSet`/`subSet`/`tailSet`/`headMap`/`subMap`/`tailMap` are all **wrapped one more layer** —
  "a container that has been checked must not hand out a view that is not checked" is the same in all four classes.
- **One thing recorded as it is (written in the class comment)**: `CheckedMap::GetEntrySet` does **not** wrap a layer,
  so **`SetValue` through the entry set is not checked** (Java checks this place with a checked entry).
  This is one place this batch **knew about and did not do**. It is written down, not left for someone to step on.

**Four cases**: a set refuses the wrong type; a sorted set refuses the wrong type, `First`/`Last` are the set's own answers, and adding the wrong type inside `headSet`
is also refused; a map checks each half on its own, `PutAll` refuses the whole batch, and `Add` of `keySet`/`values` is also refused; a sorted map's
`FirstKey`/`LastKey`, putting the wrong value inside `headMap` is refused and putting the right one goes in, and `nullptr` of all four factories is not wrapped.

**All 3 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut169.py`): it checks only the key and not the value, `PutAll` does not pre-check
(a bad one goes in too), and `headSet` hands out the span that was **not wrapped**. The restored baseline is all green (58/58).

### 6.179 `Collections.CheckedList`: the two entries that belong to the list itself must also be checked (2026-11-02, same directory, 3 cases)

The `CheckedCollection` of §6.178 only checks `Add`/`AddAll`; a list also has **two entries of its own** — `Set(index, e)` and
`Add(index, e)` — and this batch adds them (`testCollections` 51 → **54 cases**): `CreateCheckedList(IList*, const InterfaceID&)`.

- **Inherit `CheckedCollection` and then implement `IList`**: every question is forwarded to the list that is wrapped; `Add` (the element form) is forwarded to the parent's implementation
  (the parent has already checked), and `Add(index)`/`Set(index)` check themselves.
- **A window is checked too**: what `SubList` hands back is **not** that span of the wrapped list, but `CreateCheckedList(cut, mType)` **wrapped one more layer** — the same family as the hole "an unchangeable collection hands out a changeable span": **a collection that has been checked must not
  hand out a span that is not checked**. The case pins this on purpose (a `Set` of the wrong type into the window must be refused).
- **`AddAll(index, c)` likewise checks all of them first and then adds**, consistent with the parent's `AddAll`.

**Three cases**: `Set(0, wrong type)` / `Add(1, wrong type)` are each refused, both places of the right type get in, `Set` answers back the element that was replaced,
and `Set` inside the window is also refused; `IndexOf`/`LastIndexOf`/`Remove(index)`/`Remove(element)`/`IsEmpty` are all the list's
own answers (`IndexOf` of another type answers -1 rather than an error); `nullptr` is not wrapped.

**All 3 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut168.py`): `Set(index)` does not check, `Add(index)` does not check,
and `SubList` hands out the span that was **not wrapped**. The restored baseline is all green (54/54).

### 6.178 `Collections.CheckedCollection`: the type is checked at the moment it is put in (2026-11-02, same directory, 3 cases)

The first step of the `CheckedXxx` family (`testCollections` 48 → **51 cases**): `CreateCheckedCollection(ICollection*, const InterfaceID&)`.

- **What the type check uses**: Java's `Class.isInstance(e)` is `obj->Probe(iid) != nullptr` on this side
  (`IInterface::Probe(const InterfaceID&)`, the same way of judging a type as in `ImmutableGregorianDate` and `Locale`).
  It is not any conversion in `CoreUtils` — those **take a value**, they do not **judge a type**.
- **What it answers**: something that is not on the type answers `E_CLASS_CAST_EXCEPTION` (Java's `ClassCastException`; this code
  **was already there** in `como::core`. The previous batch could not find it by searching `comoerror.h` because only that file was searched).
- **`AddAll` checks all of them first and then adds**: the same as Java's `checkedCopyOf` — first copy the source into an array and check one by one, and put them in only when all of them pass,
  so "a batch that has a wrong element" **lets none of them in**, rather than letting half a batch in. The case pins this one on purpose.
- **`Remove`/`Contains` do not check**: taking out another type is only "it is not here", and Java is the same; in the case `Remove(box(3))`
  answers NOERROR+false rather than being refused.

**Three cases**: putting the right type in, putting the wrong one is refused on the spot and the collection is unchanged; questions are forwarded to the wrapped collection (count/contains/walk once),
a batch that has a wrong one does not go in as a whole, a batch that is all right goes in as a whole, and taking the wrong element answers "not there"; `nullptr` is not wrapped.

**All 3 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut167.py`): nothing is checked, a batch is not pre-checked (a wrong one goes in too),
and `Remove` also checks (taking another type is refused rather than "not there"). The restored baseline is all green (51/51).

**Checked views still missing** (the next batch): `CheckedList` (the two places `Set(index)`/`Add(index)` have to be checked), `CheckedSet`,
`CheckedSortedSet`, `CheckedMap` (one type each for the key and the value), `CheckedSortedMap`.

### 6.177 `Collections.AsLifoQueue`: use a deque as a last-in first-out queue (2026-11-02, same directory, 3 cases)

The last name on the list of "this side has no corresponding API" (`testCollections` 45 → **48 cases**):
`Collections::CreateAsLifoQueue(IDeque*)` hands back an `IQueue`.

- **Where the six questions land**: `Offer`→`OfferFirst`, `Poll`→`PollFirst`, `Peek`→`PeekFirst`;
  `Add`/`Remove`/`Element` **do not have to be written** — the three methods of `AbstractQueue` already forward to
  `Offer`/`Poll`/`Peek` (Java's `AbstractQueue` likewise), so inheriting them is already right.
- **Only five questions are implemented**: the three above + `GetSize` (asks the `ICollection` surface of the deque, and does not count by walking once)
  + `GetIterator` (the deque's own walk, front to back — exactly the order things are taken out).
- **It is a view, not a copy**: clearing the view clears the deque (the case pins this). On an empty queue, `Element`/`Remove` answer
  `E_NO_SUCH_ELEMENT_EXCEPTION`, and `Peek`/`Poll` answer empty — Java's two ways of asking each answer their own.
- **One note on the call surface for the record**: `IQueue` has only its own six questions. `GetSize`/`Contains`/`GetIterator`/`Clear`
  are all on `ICollection` (what `@Involve` brings in is **another interface slot**), so the case has to
  `ICollection::Probe(queue)` to ask them — the first version was written as `queue->GetSize`, and the compile reported "IQueue has no such member".

**Three cases**: three elements go in, both `Peek` and `Element` answer the last one, `Poll`/`Remove` answer c/b/a in order, and the two ways of asking an empty queue
each answer their own; an element that went in through `Offer` is in the deque, the counts agree, the walk is front to back, and clearing empties both sides together; `nullptr` is not wrapped.

**All 3 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut166.py`): what goes in goes in at the **back** (it became an ordinary queue),
what comes out comes out from the **back**, and what is looked at looks at the **far** end. The restored baseline is all green (48/48).

**"No corresponding API" on the list is cleared to zero here**: `NewSetFromMap` (§6.176), `AsLifoQueue` (this section),
and the wrapper family (§6.173/§6.174) have all landed; `CheckedXxx` and the wholly missing classes (`IdentityHashMap`/`WeakHashMap`/
`EnumMap`/`EnumSet`/`Scanner`/`Timer`/`ResourceBundle`/18 exception classes) are the **functional surface**, counted separately.

### 6.176 `Collections.NewSetFromMap`: a set played by the keys of a map (2026-11-02, same directory, 3 cases)

After §6.173/§6.174 filled in the wrapper family, two names of "this side has no corresponding API" were still left on the list. This batch fills in the first
(`testCollections` 42 → **45 cases**): `Collections::CreateSetFromMap(IMap*)`.

- **`SetFromMap`** (an implementation of `ISet`, holding the map): `Add` is `Put(key, TRUE)`, and **the answer is "that place
  was originally empty"**; `Remove` is `Remove(key)`, and the answer is "it was originally there"; `Contains` asks `ContainsKey`;
  `GetSize`/`IsEmpty` ask the map; `Clear` clears the map; `GetIterator`/`ToArray` walk the map's key set.
  **So "what is in the set" and "what the map's keys are" are the same thing**, not two copies of the data.
- **One detail taken from Java**: the value that is put in is **that one** boxed true in the process (a `static AutoPtr` inside the function),
  not a newly made one each time — what Java puts is also that one object, `Boolean.TRUE`.
- **One thing recorded as it is**: the iterator of `SetFromMap` **can remove** (what it walks is exactly the iterator of the map's key set, and Java's
  is the same), unlike the key set of `Selector` in §6.175 — that one cannot remove. The reasons the two differ are both written in the comments.

**Three cases**: a key written into the set is in the map, the same key a second time does not count as new, and `Remove` answers "was there / was not there"; a key
put into the map is then in the set, both `ToArray` and a walk are right, **removing during the walk takes the key out of the map as well**, and `Clear` empties
both sides together; `CreateSetFromMap(nullptr)` answers empty.

**All 2 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut165.py`): a key that was already there is answered as "new",
and `Contains` does not ask the map. The restored baseline is all green (45/45).

### 6.175 The Set of `Selector` changed from a copy to a live view (2026-11-02, same directory, 2 cases)

What §6.169 gave was a **copy**, and the contract wrote "after cancel, the old copy still holds that key". This batch changes it to Java's
**live view** (`ISelector` cdl 0.4.0) — the criterion changed with it: `testSocketChannel` 41 → **42 cases**.

- **`AKeySet`** (an implementation of `ISet`, holding the selector): `GetSize`/`IsEmpty`/`Contains` **ask afresh** every time
  of the selector (so after one key is cancelled, the Set in hand is immediately one smaller); `GetIterator` takes the keys standing there at that moment into one walk **before it walks**
  (this is written in the contract: the view is live, and the walk is the moment the walk starts);
  add and remove both answer `E_UNSUPPORTED_OPERATION_EXCEPTION` (Java's key set cannot be changed either).
- **How `selectedKeys` and `keys` differ**: in Java **the ready set can be removed from**, and removal "clears that key of readiness"
  (dereference), while the key itself keeps standing. This side does the same: `AKeySet::Remove` accepts only on the ready set,
  clears that key's readyOps to 0, `IsValid` still answers true, and it is still in the selector — the case pins each of these.
- **One ordering in the implementation**: an "ask afresh" such as `GetSize` must go through the selector's four internal questions `CountOf(Holds/KeyAt/Deselect)`,
  and the view must not store a count of its own — storing one would be a copy again.

**Two cases**: the assertions of `WhatTheSelectorAnswersAsASet` are changed to the live view (after cancel **the old Set is empty too**, and add and remove are refused);
the new case `TheFoundSetCanBeTakenFromAndTheKeySetCannot` (walking the ready set once answers that key, removal clears readiness while the key
still stands, the key set cannot remove, walking its iterator cannot remove either, and the bytes are still there and have not been read away).

**All 3 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut164.py`): `GetSize` forgot that it only answers the ready set,
removal does not clear readiness, and the key set also allows removal. The restored baseline is all green (42/42).

### 6.174 The other half of the wrapper family: the three sorted ones (2026-11-02, same directory, 4 cases)

§6.173 filled in `SynchronizedMap`. This batch fills in the **sorted** half (`testCollections` 38 → **42 cases**):

- **`SynchronizedSortedSet`** (inherits `SynchronizedSet`, and also implements `ISortedSet`): `Comparator`/`First`/
  `Last`/`HeadSet`/`TailSet`/`SubSet` all `AutoLock` and then forward to the wrapped set; **every span that is handed out also carries
  the same lock** (`CreateSynchronizedSortedSet(cut, mMutex)`) — what Java hands out is also that wrapped span,
  not the span inside.
- **`SynchronizedSortedMap`**: `Comparator`/`FirstKey`/`LastKey`/`HeadMap`/`TailMap`/`SubMap`,
  and likewise the span that is handed out is wrapped and shares the mutex.
- **`UnmodifiableSortedSet`** (inherits `UnmodifiableSet`): the questions that read answer as they are; `Add` refuses
  (`E_UNSUPPORTED_OPERATION_EXCEPTION`); **the span that is handed out is unmodifiable too**
  (`CreateUnmodifiableSortedSet(cut)`) — Java is so, and this is exactly the classic hole "an unchangeable collection hands out a changeable span".
- **One pit in the order of class declarations (the compiler reported it)**: `SynchronizedSortedMap` must be written **after** `SynchronizedMap`
  (inheritance has to see the complete definition). The first version inserted it in front, and the compiler reported "`SynchronizedMap` is not a direct base class";
  `ISortedSet` also has to be explicitly included in `Collections.h`. **Also, `ISortedSet` brings its own `Add`/`GetIterator`
  two slots** (it does not inherit `ISet`). All three new classes have to implement them, or they are abstract classes — the compile report "invalid new-expression
  of abstract class type" comes from exactly this.

**Four cases**: a locked sorted set (after writing, `First`/`Last` are the two ends, `HeadSet`/`TailSet`/`SubSet` are each their own
span, adding into a span changes the whole set along with it, and in natural order `Comparator` answers empty); a locked sorted map (`FirstKey`/
`LastKey`, the share of the three spans); an unmodifiable sorted set (`Add` refuses, and `Add` inside `HeadSet` also refuses); all three `nullptr`
places are not wrapped. **One expected value was computed wrong and corrected**: after adding `"aa"` into `HeadSet("b")`, `TailSet("b")` is **2**,
not 3 — `"aa"` stands in front of `"b"`, which is exactly what "asking a sorted set" means (written into the case comment).

**All 3 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut163.py`): the two ends answer backwards, `FirstKey` does not answer,
and an unmodifiable set hands out a span that is **modifiable**. The restored baseline is all green (42/42).

### 6.173 The wrapper family of `Collections`: `SynchronizedMap` filled in (2026-11-02, same directory, 3 cases)

Of the 53 methods of `CollectionsTest`, this side has all along been missing a whole block of **wrappers**: `UnmodifiableList/Set/SortedMap`
and `SynchronizedCollection/List/Set` already exist, but **there is no `SynchronizedMap`** (calls such as `DatagramChannel`
are maps everywhere, and a locked map is the most commonly used kind). This batch fills it in (`testCollections` 35 → **38 cases**):

- **`Collections::SynchronizedMap`** (the class + two factories `CreateSynchronizedMap(m[, mutex])`):
  16 questions (`GetSize`/`IsEmpty`/`ContainsKey`/`ContainsValue`/`Get`/`Put`/`PutAll`/`PutIfAbsent`/
  `Remove`/`Clear`/`GetKeySet`/`GetValues`/`GetEntrySet`/`Equals`/`GetHashCode`) all, after `AutoLock`,
  are handed as they are to the wrapped map — the same writing as the existing `SynchronizedCollection` (the default mutex is the wrapper
  itself, and no "cannot be locked" hole is left).
- **One thing recorded as it is**: `IMap` on this side **has no `ToString` question** (the family has `Equals`/`GetHashCode`),
  so the wrapper class does not have it either — not an omission, but following what the interface actually has. The first version wrote a `ToString` override the way Java does,
  and the compile immediately reported "IMap has no such member". Deleting it was enough.
- **`Equals` needs one more step of thought**: when the wrapper asks "are you me", it answers true directly, and **must not** forward to the wrapped map —
  that would lock the same mutex again (the same thread locking again), the classic
  way of writing "equal objects circling each other" into a deadlock.

**Three cases**: something written in through the wrapper is in the map, something written in the map is answered by the wrapper, size/contains agree, and `Remove`
answers the old value back; the wrapper and the map it wraps are equal, `keySet`/`values`/`entrySet` all answer and agree in size, and after clearing both sides
are empty, and getting a key that does not exist answers empty; `CreateSynchronizedMap(nullptr)` answers empty rather than wrapping nothing.

**All 2 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut162.py`): the wrapper's `Get` is not handed to the map,
and `nullptr` is wrapped anyway. The restored baseline is all green (38/38).

**Wrappers still missing** (recorded as they are, the next batch): `SynchronizedSortedMap`, `SynchronizedSortedSet`,
`UnmodifiableSortedSet`, `CheckedXxx`, `NewSetFromMap`, `AsLifoQueue` (the last two have no corresponding API on this side).

### 6.172 The bounds of `StringBuilder`: every "place that is not a place" gets the same code (2026-11-02, same directory, 2 cases)

Let this be said clearly first: of the **40 methods of `IStringBuilder`, the existing 29 cases already cover all of them** (`Reverse`/`SetLength`/
`Replace`/`Substring`/`LastIndexOf`/`Delete`/`EnsureCapacity` are all already in use), so "29 against 57"
is not an omission. It is a difference of **method-name granularity**. What this batch fills in is what those harmony methods are really asking — **the answer on the boundary**
(`testStringBuilder` 29 → **31 cases**):

- One case pins "every place that is not a place gets the same code": outside the start and end of `GetCharAt`/`SetCharAt`/`DeleteCharAt`/`Insert`,
  a reversed range and an out-of-bounds end of `Delete`/`Replace`, a negative start and a reversed order of `Substring`, a negative of `SetLength`
  — all `E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION`, and **the text was not changed even once**.
- One case pins "empty text accepts those questions that change nothing": `Reverse`/`SetLength(0)`/`TrimToSize`/
  `Insert(0, "")` none of them error.

**One correction against the true value (the most valuable line of this batch)**: `Delete(0, 9)` and `Replace(0, 9, "x")` on a text of only four
characters, I at first asserted must be **refused**; what the implementation answers is **truncation** (`""` and `"x"`). **The JVM probe was run first**
(`delete(0,9)` → ok, `replace(0,9,"x")` → ok, `delete(3,1)` → SIOOBE, `insert(5)` → SIOOBE,
`substring(2,1)` → SIOOBE) before it was certain: **the implementation is right, and my memory was wrong** — `AbstractStringBuilder`
**truncates** when `end > count`, it does not throw. After the case was changed, all green, and this boundary was written into the case comment.

**On the code-point family** (harmony methods such as `appendCodePoint`/`codePointAt`/`codePointCount`/`offsetByCodePoints`):
`Char` on this side is **`char32_t` (a whole code point)**, not Java's UTF-16 unit — `GetCharAt`/
`Append(Char)` **are already code-point operations**. Building another set of `CodePointAt` under Java's names would only be **a duplicate under another name**,
so **it is not done**, and the reason is written here. This is a **model difference** from Java, not a missing item.

**All 2 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut161.py`): `GetCharAt` accepts an out-of-bounds position,
and `Delete` accepts a reversed range. The restored baseline is all green (31/31).

### 6.170 The other half of `Arrays`: `Sort` and `CopyOfRange` (2026-11-02, same directory, 6 cases)

`Arrays` has all along had only `BinarySearch` and not `Sort` — the other half of search is not there, which is a tool missing one leg;
`CopyOfRange` (a dozen methods in `ArraysTest`) has all along been missing too. This batch fills them in (`ArraysTest` 45 → **51 cases**):

- **`Sort`**: both the whole-array form and the range form of seven primitive types (`std::sort`, value semantics, nothing that can fail),
  and four forms of an object array (natural order `IComparable`, a given `IComparator`, each with a range).
  That object half uses a **stable sort**: Java's `Arrays.sort(Object[])` promises "elements that compare equal keep their original order",
  and the case pins this with two equal `Integer`s.
- **`CopyOfRange`**: the start must land inside the array (otherwise `E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION`),
  the end **may pass the end** (the part past it is filled with 0/null, and Java is so), and a start greater than the end answers
  `E_ILLEGAL_ARGUMENT_EXCEPTION`. One each of eight element types (a template).
- **One thing recorded as it is**: Java's `sort(Object[])` throws `ClassCastException` for an element that cannot be compared.
  This tree does not have that exception code. What it answers is `E_ILLEGAL_ARGUMENT_EXCEPTION`, written in the comment;
  when the comparison itself fails, an array that is half sorted **does not continue**, and that failure is handed back as it is (the sorter's comparator notes the first
  failure and makes later comparisons all answer false, and after sorting hands the failure out) — "cannot be sorted" must not be answered as "sorted".
- **One note on the shape**: these methods in Java are `void` (or throw); this side uniformly answers `ECode`, lined up with
  the existing writing of `Arrays::Fill`/`CopyOf`.

**Six cases**: sorting the whole array of three types + empty/single element; a range sort does not move the two ends, and an empty range and a single-element range do nothing;
the code of each of four illegal ranges, and the array **was not changed**; objects sorted in natural order and by a given comparator (reverse order); equal elements keep
their original order; the three ways of taking `CopyOfRange` and the three refusals.

**All 3 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut159.py`): primitive types are not sorted, the object order is reversed
(`result < 0` changed to `result > 0`), and the part past the end is filled with the last element rather than zero. The restored baseline is all green (51/51).

### 6.169 The Set view of `Selector` (2026-11-02, same directory, 1 case)

§6.166 wrote "Java answers a Set, this side answers by position" as a difference. This batch fills the Set in (cdl 0.3.0):
`GetKeys(ISet&&)` and `GetSelectedKeys(ISet&&)`, packed with this tree's own `CHashSet`.

- **From 2026-11-02 it is a live view** (§6.175 replaced the first version's copy): `keys()`/`selectedKeys()` are the same as Java,
  and what they answer is what the selector looks like **at this moment** — after a key is cancelled, it is no longer in the Set that was taken before.
- Deciding it this way is not laziness: making a live Set that changes with the selector needs a collection of one's own that changes by itself (the implementation of `ISet` hangs
  the selector's callbacks), and that is another component's work; first giving a copy whose semantics are fixed, and that the caller will not be startled by a change behind its back,
  is more honest than giving the appearance of "something that looks like a live view".

**One case** (`testSocketChannel` 40 → **41 cases**): after registration there is one key in `GetKeys`, and `Contains` is true;
before looking, `GetSelectedKeys` is empty; the other side writes three bytes, and after `Select`, `GetSelectedKeys` holds exactly that key;
after cancel **the old copy still has one**, and the new copy is zero.

**All 2 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut158.py`): every key is answered as "already ready",
and a key that has failed still counts as held. The restored baseline is all green (41/41).

### 6.168 An attachment on a key, one channel one selector, a connection that does not wait (2026-11-02, same directory, 4 cases)

The three remaining shape differences after §6.166/§6.167 are filled in by this batch:

- **The attachment of `ISelectionKey`** (cdl 0.2.0): `GetAttachment`/`SetAttachment`.
  Anything may be attached, and attaching **empty** is taking it off; **after the key fails, the attachment is still there** (Java is so: after `cancel`,
  `attachment()` still answers), and the case pins this one.
- **One channel can be watched by only one selector**: the selector has a process-level table of "who is watching whom"
  (`map<ISelectableChannel*, Selector*>`, locked). **Another selector** coming to register the same channel answers
  `E_ILLEGAL_STATE_EXCEPTION` (Java's `IllegalSelectorException`); **the same selector** asking again
  is not a second key, but **the original key**, with the interest changed to what is wanted this time (Java's registration semantics);
  after the key is `Cancel`led or the selector is `Close`d, the channel **can be registered by someone else again**.
- **A connection that does not wait** (`ISocketChannel` cdl 0.5.0): `Connect(address, connected)` — a channel that waits
  answers only when it has connected, and answers **true**; when it does not wait it may only "start", answers **false**, and sets `IsConnectionPending` true,
  and `FinishConnect` (asking `SO_ERROR`) finishes it; `Connect` while already connected or while connecting answers
  `E_ILLEGAL_STATE_EXCEPTION` (Java's AlreadyConnected), and `FinishConnect` while not connecting refuses the same way
  (Java's NoConnectionPending). `Select` also gained the event mapping of `OP_CONNECT`: when a key asks for "connection complete"
  it waits by `POLLOUT`, and the ready set answers `OP_CONNECT` — exactly the standard practice in Java before `finishConnect`.

**Four cases** (`testSocketChannel` 35 → **40 cases**, one of them a branch case added this round): the attachment back and forth, still there after failure;
a second selector is refused, registering again with the same selector gets the same key and the interest is updated, and after cancel someone else can register; a non-waiting start
connects, and the selector waits until `OP_CONNECT` and then `FinishConnect`, and after that real send and receive; refusal of an empty address / already connected / not connecting.
**The fifth case `AMadeConnectionSaysSo` was forced out by mutation**: a non-blocking connect on loopback is **always** `EINPROGRESS`,
so the branch "if already connected, answer true" had never been executed — it was pinned only by adding a case of a **blocking channel** connecting in the boolean form.

**All 3 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut157.py`): the attachment is not saved, one channel can be registered with more than one,
and a connection that is already made answers false (the third group was **green** in the first round, because that branch above was not covered). The restored baseline is all green (40/40).

### 6.167 Wakeup: `Wakeup()` (2026-11-02, same directory, 1 case)

The third layer. One thread is waiting inside `Select(-1)`, and another thread has to end this wait — that is Java's `wakeup`.

- **A gate of its own**: the selector `pipe(2)`s a pair of descriptors in `Constructor`, and both ends are set to **not wait**
  (`O_NONBLOCK`). The reading end, on every `Select`, is waited together with the keys as an extra `pollfd` (`POLLIN`);
  `Wakeup()` writes one byte to the writing end. Before `Select` returns it **drains the gate**, so "woken this once"
  does not become "woken every time after". The read end is wrapped in an `IFileDescriptor` (what the system wait wants is a descriptor,
  and that is also what `CStructPollfd::New` accepts).
- **Both close and destruction let this gate go**: `Close` closes both descriptors, and the destructor covers it once more (when the object is dropped without being closed,
  the descriptors must not be carried into nothing).
- **One thing recorded as it is**: after `Wakeup()`, the **next** `Select` waits again (this is Java's semantics: a wakeup takes effect only for
  the current one or the one immediately after); the case pins
  this with "the second `Select(100)` must **use up** at least 60 milliseconds", and that is exactly what caught the mutation "the gate is not drained".

**One case** (`testSocketChannel` 34 → **35 cases**): another thread wakes it after 100 milliseconds, and `Select(-1)` (wait to the end)
returns **within three seconds** and finds not one key ready (lower bound of time 50 milliseconds, upper bound 3 seconds: it both proves that it waited, and proves that it was
woken rather than timed out); the following `Select(100)` again uses up more than 60 milliseconds, which shows the gate has been drained.

**All 2 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut156.py`): `Wakeup` writes nothing
(caught by **hanging**), and the gate is not drained (the second `Select` returns at once, caught by the time-limit assertion). The restored baseline is all green (35/35).

### 6.166 Multiplexing: `Selector` and `SelectionKey` (2026-11-02, same directory, 4 cases)

The second layer. §6.165 lets three channels avoid waiting. This layer lets them **be waited together**:

- **`ISelectionKey`**: `GetChannel`/`GetInterestOps`/`SetInterestOps`/`GetReadyOps`/
  `IsValid`/`Cancel`. **Rewriting interest** has to be while the key is still standing (otherwise `E_ILLEGAL_STATE_EXCEPTION`),
  and it can only be bits the channel's `ValidOps` has (otherwise `E_ILLEGAL_ARGUMENT_EXCEPTION`).
  **`Cancel` only makes the key invalid. It does not clear interest** — this follows Java (`interestOps` still answers the original value after `cancel`).
  The first version cleared it to zero in passing, so the mutation "still watched after cancel" **could not be caught**. It turned red only after the change back to Java's semantics (on record).
- **`ISelector`**: `Register`/`Select(timeout)`/`GetKeyCount`+`GetKey(place)`/
  `GetSelectedKeyCount`+`GetSelectedKey(place)`/`Close`/`IsOpen`. **What Java answers is a Set. This side answers by
  position** (first answer the count, then take by position) — written in the contract, because this tree does not yet have a collection of its own that can be handed out.
- **`Select` is `poll(2)`**: each key that is still standing is filled, by its interest, into `POLLIN`/`POLLOUT`,
  and one system call asks them all; `revents` is translated back to `OP_READ`/`OP_WRITE` (when a key asks `OP_ACCEPT`, answer `OP_ACCEPT`),
  and hangup/error also count as "readable" — the same as Java, hangup is a message the reading side has to handle. Before each look, the previous readiness is
  **cleared to zero** (otherwise it would answer the old message from last time).
- **Refusal**: `Register(null)` → NPE; ops of 0, or a bit the channel does not have → IAE; **the channel is waiting** →
  `E_ILLEGAL_STATE_EXCEPTION` (Java's `IllegalBlockingModeException`, because "when to ask" should be decided by
  the multiplexer, not by the channel itself); a closed selector → every question is ISE; when there is no key, `Select` answers 0 at once.
- **One question for the multiplexer**: `ISelectableChannel` gained `GetFileDescriptor` (cdl 0.2.0),
  and each of the three channels hands over its `mFd`; Java's `SelectorImpl` asks the channel the same way (`SelChImpl.getFD`).

**Four cases** (`testSocketChannel` 30 → **34 cases**): a watched channel is found as soon as the other side writes once, and what is found
is `OP_READ`, and the channel then really reads those three bytes; a channel that is waiting cannot be registered, ops of 0 or ops that do not fit the channel are refused,
a key after cancel cannot have its interest changed again, and every question of a closed selector is refused; **bytes that come in after cancel are no longer found**
(and after cancel `GetInterestOps` still answers the original value — that Java-semantics line); when only one of two channels is ready, `Select` answers 1,
`GetSelectedKey(0)` is that one, taking by position out of bounds answers IAE, the result of looking changes with the interest, and closing the selector invalidates the keys along with it.

**All 3 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut155.py`): a channel that is waiting can also be registered,
`Watches()` does not look at validity (still watched after cancel), and the ready set is never filled. **One thing recorded as it is**: the second group was
**green** in the first round, because `Cancel` cleared interest to zero in passing, so the writing "do not look at validity" still did not watch it — after changing it to
Java's semantics (only invalidate, do not clear interest) and writing this behavior into the case assertion, it turned red only on the third round.

### 6.165 The selectable surface: `ISelectableChannel` and `ConfigureBlocking` of the three channels (2026-11-02, same directory, 4 cases)

The first layer of `Selector`. The premise of multiplexing is that **a channel can avoid waiting**: a channel that waits would drag the caller of `select`
with it, so first let the three channels be able to answer "there is nothing now" rather than wait.

- **The new interface `ISelectableChannel`**: `ConfigureBlocking`/`IsBlocking`/`ValidOps`, plus Java's four
  constants (`OP_READ 1`/`OP_WRITE 4`/`OP_CONNECT 8`/`OP_ACCEPT 16`, the numbers copied from Java, and what a caller reads
  is the same set of numbers). All three channels (`SocketChannel` 13, `ServerSocketChannel` 16, `DatagramChannel` 5)
  implement it — so the multiplexer has one common type it can accept.
- **`ConfigureBlocking` really does change the descriptor**: after `fcntl(F_GETFL)`, add or remove `O_NONBLOCK`; `IsBlocking` answers
  even after close, as Java does; after close, `ConfigureBlocking` answers `E_ILLEGAL_STATE_EXCEPTION`.
- **Three ways of answering "not waiting"** (all at the channel layer, translating the system's words into Java's words):
  `Read` has the bridge translate `EAGAIN` into **0** (the bridge already had this line, in use since §6.156);
  when not waiting, `Write` **tries only once**, and `EAGAIN` answers **0** (the bridge's `Write` waits until the write is finished, which is the semantics of "waiting");
  `Accept` and a datagram's `Receive` answer "nothing to accept / no datagram" as **empty** (Java answers null);
  a datagram's `Send`, when not waiting, answers "no room" as **0**. **One thing recorded as it is**: the bridge translates a datagram's `EAGAIN`
  into `E_SOCKET_TIMEOUT_EXCEPTION` (Java likewise; that mapping is for `DatagramSocket.receive`),
  and the channel layer catches it and changes it to 0/empty. The comment says "this is the channel's word, not the socket's word".

**Four cases** (`testSocketChannel` 26 → **30 cases**): when not waiting, a read gets 0 and **answers within a thousand milliseconds** (a time-limit assertion —
this is the criterion of "not waiting"; answering 0 while still waiting is still waiting), and bytes the other end then sends are read at once; a server that is waiting
answers empty when it does not accept a connection, and accepts as usual when there is one; when not waiting, receiving no datagram answers empty and there is no sender; each of the three channels' `ValidOps`,
and after close `ConfigureBlocking` is refused while `IsBlocking` still answers.

**All 4 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut154.py`): the descriptor is not really changed (caught by **hanging**,
which is exactly the consequence of the writing "answer 0 but still waiting"), `ValidOps` reports only readable, an acceptable connection answers failure when it does not exist,
and no datagram answers failure. The restored baseline is all green (30/30).

### 6.164 Socket options: both sides of four settings (2026-11-01, same directory, 3 cases)

The seventh block of the socket family, `ISocketChannel` 0.4.0: `GetTcpNoDelay`/`SetTcpNoDelay` (`IPPROTO_TCP`/`TCP_NODELAY`),
`GetKeepAlive`/`SetKeepAlive` (`SO_KEEPALIVE`), `GetReceiveBufferSize`/`SetReceiveBufferSize` (`SO_RCVBUF`),
`GetSendBufferSize`/`SetSendBufferSize` (`SO_SNDBUF`), all through `IOs::GetsockoptInt`/`SetsockoptInt`.

- A size less than or equal to 0 answers `E_ILLEGAL_ARGUMENT_EXCEPTION` (the same as Java); after close, all eight questions answer
  `E_ILLEGAL_STATE_EXCEPTION`.
- **One thing recorded as it is**: after `SetRecei*BufferSize(4096)`, what `Get*` answers is often **greater than** 4096 — the system counts
  the bookkeeping in as well (Linux answers twice), and does not hand the request back as it was; the case therefore judges `>= the requested value`,
  not equality.
- All eight questions only check "open". They do not require already connected: Java's `setReceiveBufferSize` is accepted on an unconnected channel too
  (the case has one that asks while still unconnected).

**Three cases** (`testSocketChannel` 23 → **26 cases**): the default false of `TCP_NODELAY` and setting it back and forth, and setting `SO_KEEPALIVE`
back and forth; both buffer sizes "not less than the requested value"; size 0/negative is refused, and after close all eight questions are refused.

**All 2 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut153.py`): `TCP_NODELAY` is written onto
`SO_KEEPALIVE`, and a size of 0 is accepted too. The restored baseline is all green (26/26).

### 6.163 Scatter and gather: one ask, several buffers (2026-11-01, same directory, 3 cases)

The sixth block of the socket family, `ISocketChannel` 0.3.0: `Read(Array<IByteBuffer*>, offset, length)` and
`Write(Array<IByteBuffer*>, offset, length)`, corresponding to Java's `ScatteringByteChannel` /
`GatheringByteChannel`.

- **One ask, several buffers**: the receiving side fills them one by one starting at the `offset`-th, and **the next one is reached only when the previous one is full**;
  when not even one can be read, answer -1 (the first buffer is already empty), and if a 0 is read along the way, answer with what has already been received. The sending side writes them one by one,
  and each buffer's position advances with the amount written out.
- **One implementation choice (written down)**: the system's `readv`/`writev` (present in `IOs`) accept only **direct buffers**, and the buffers the caller
  hands over are not necessarily those — so this version is a **loop buffer by buffer**, going through the single-buffer `Read`/`Write` that have already been asked many times.
  For a blocking channel the semantics are equivalent. The cost is possibly a few more system calls; switch it when there is a common surface of "direct buffer".
- **One pit on the test side (I stepped on it)**: assigning `Array<IByteBuffer*>` with `[]=` does **not** AddRef, while array destruction
  does Release — running it directly produced a double free (a crash of `_int_free` inside `RefBase::DecStrong`). The `Poll`
  comment of `IOs` had already written this line. The case was changed to `Set(index, value)`. **The second time for a pit of the same family** (the previous time was
  the datagram adoption).

**Three cases** (`testSocketChannel` 20 → **23 cases**): two buffers sent at once (the other end reads "abcd", and each of the two buffers moves 2);
two buffers received at once (the first is limited to 4 bytes, so "abcd"+"efghij"); five groups of refusal (an empty element in front, an out-of-bounds
offset/length, after close) — **the first slot of the refusal case is deliberately an empty element**, otherwise the first read would wait for the other end's data.

**All 3 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut152.py`): scatter fills only the first buffer,
gather writes only the first buffer, and the run does not check (out of bounds / an empty slot, caught by **hanging**). The restored baseline is all green (23/23).

### 6.162 Half-close: `ShutdownInput` / `ShutdownOutput` (2026-11-01, same directory, 3 cases)

The fifth block of the socket family, `ISocketChannel` 0.2.0: **close one half, and the other half goes on as usual**.

- `ShutdownOutput()`: `shutdown(fd, SHUT_WR)` — after the other end has read what was already written, it reads **EOF**, and this writing side
  answering `Send`/`Write` again answers `E_ILLEGAL_STATE_EXCEPTION` (Java is so for an already-closed channel), and **read is still usable**.
- `ShutdownInput()`: `shutdown(fd, SHUT_RD)` — reading again on this side answers **-1** (no more content is coming), and write is still usable.
- Closing the same half again has no side effect; both unconnected and already closed answer `E_ILLEGAL_STATE_EXCEPTION` (Java's
  NotYetConnected / ClosedChannel).

**Three cases** (`testSocketChannel` 17 → **20 cases**): after the write end is closed, the other end reads EOF, write is refused, and read still goes through;
after the read end is closed, a read answers -1, and write still goes through; refusal while unconnected and after close, and closing again has no side effect.

**3 mutation groups** (`/home/xilong/hd8t/tmp/gb140/mut151.py`): not really `shutdown(SHUT_WR)` (the other end waits forever,
caught by **hanging**), and write is still allowed after the write side is closed (caught by **SIGPIPE**, rc=141). Two groups red;
**the third group is equivalent** (recorded as it is): removing the early return "after closing read, a read answers -1" is still green — `IoBridge::Read` already
translates a 0 answered by the system into -1, so that early return only saves one system call, and the behavior is unchanged.

### 6.161 The `Channels` helper: six factories, four roads between channels and streams (2026-11-01, new directory, 4 cases)

§7.18 recorded that `ChannelsTest` (19 methods) lacks a foundation. What the previous round added,
`IReadableByteChannel`/`IWritableByteChannel` (§6.159), is exactly the foundation. This round fills in the factories:
`libcore/inc/como/io/Channels.h` + `libcore/src/como/io/ch/ch/Channels.cpp`, six static factories —
`NewInputStream` / `NewOutputStream` / `NewChannel(IInputStream)` / `NewChannel(IOutputStream)` /
`NewReader` / `NewWriter`, plus four adapter classes (`ChannelInputStream`, `ChannelOutputStream`,
`StreamReadableChannel`, `StreamWritableChannel`).

- **A view, not a copy**: closing the stream closes the channel behind it (pinned in the case: after the write end is closed, the read end answers -1).
- `NewReader`/`NewWriter` forward to this side's existing `CInputStreamReader`/`COutputStreamWriter`.
  **One thing recorded as it is**: the reader/writer on this side do not take a capacity parameter. `minBufferCapacity` is only a hint
  (`< 0` answers `E_ILLEGAL_ARGUMENT_EXCEPTION` as Java does, and `0` is accepted and not refused) — not exactly the same as Java's
  "capacity is a lower bound", written into the cdl comment.
- **Two implementation details (the first version stepped on both)**: `ChannelInputStream::Read` at first took the bytes already read with a **relative** bulk get,
  but one read of the channel had already pushed the buffer position to the end, so what was taken was empty (the case went red on the spot) — changed to
  an **absolute** take, byte by byte, starting at 0; the case of `NewReader` was at first set up on a full-duplex pipe, and the read end waits when there is no data,
  so it was changed to "write into a byte-array stream → then use that as the channel and the reader", and does not depend on the timing of blocking.

**Four cases** (new directory `test/libcore/como/io/channels`): the stream is a view of the channel (write in, read out, -1 after the write end is closed);
the channel is a view of the stream (read a byte-array stream, write a byte-array stream, and check `ToByteArray`); reader/writer carry text across the channel;
an empty argument of all six factories is `E_NULL_POINTER_EXCEPTION`, a negative capacity is `E_ILLEGAL_ARGUMENT_EXCEPTION`,
and a capacity of 0 is accepted.

**All 3 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut150.py`): `NewInputStream` does not refuse empty,
the bytes that were read are not handed out, and when the channel writes a stream it writes nothing. The restored baseline is all green (4/4).

### 6.160b An intermittent red of `testCircleBuffer`: a pair of reads taken as one moment (2026-11-01)

While running the full suite after B177, `runtime/util/testCircleBuffer` went red intermittently (running it alone 5 times was all green; it went red when the suite pressed it concurrently).
What failed was `WhatIsAskedOfItWhileItIsBeingWrittenIntoAndEmptiedAtOnce`. The assertion is "it cannot say empty and full at the same time".

**What was found is the assertion, not the implementation**: the watcher thread calls `isEmpty()` and `isFull()` separately, and **each of the two takes the lock on its own** —
between the two reads the writer/reader can have moved the ring, so "empty" and "full" come from two moments; the case's own comment also says
"it is an answer picked up halfway", but it asserted this as an invariant. The ring itself is not broken (a single-lock question such as `GetLength`
is right in all 11 cases).

**The fix strengthens, it does not weaken**: `CircleBuffer` gained a `GetState(empty, full)` that answers both questions under one taking of the lock,
and the watcher was changed to use it — so "empty and full at the same time" really is a defect, while the case's assertion is kept as it was. After the change, 6 runs in a row were all green.
**Recorded as it is**: this is runtime code (comort), not in libcore; it was touched because it would keep the whole suite
intermittently red, and quietly deleting it or loosening it as "a test problem" would be the wrong thing.

### 6.160 A segmentation fault on the empty path: the one place coclass fuzzing caught (B177, 2026-11-01)

This batch was originally the socket family's `Pipe` (§6.159). While running the full suite, `testLlmDevice` was found red — **it crashed**
(`timeout: the monitored command dumped core`). The gdb stack:

```
#0 strlen_avx2
#1..#3 libcore.so (FileSystem side)
#4 como::io::File::GetCanonicalPath
#5 como::io::File::GetCanonicalFile
#6 como::io::File::Mkdirs
#7 comort.so (reflection call)
```

That is: coclass fuzzing randomly touched `CFile.Mkdirs`, walked into `Canonicalize0`, and handed an **empty path** to the system's
`canonicalize(3)`, and glibc took it as text and `strlen` ran off.

**The fix (B177)**: `UnixFileSystem::Canonicalize0` refuses empty before handing it to the system (`E_IO_EXCEPTION`, the same as Java);
`File::Constructor(child, parent)` answers `E_NULL_POINTER_EXCEPTION` for an empty child or an empty parent.
**No null check was added to `File::Constructor(pathname, prefix)`**: empty text on this side (`String("")`) and
"no text" (`String()`) are the same thing (`IsNull()` is `mString == nullptr`), and an empty path in Java
is "the current directory". The HARMONY-3207 case of `FileTest` pins exactly this — adding the check would have turned that case red along with it
(the first version was sent back that way, and it is on record).

**Criterion**: `testLlmDevice` went from rc=139 to **16/16**; `testFile` 18 → **19 cases**
(`AFileOfNothingIsRefused`). **Both mutation groups are fatal signals** (that is the shape they ought to have):
removing the guard of `Canonicalize0` → fuzz crashes again at once, rc=139 (**the before-change comparison**);
removing the parent's null check → testFile crashes, rc=139. The restored baseline is all green in both places.

**Five more gates of the same family (aubsan caught the first)**: under aubsan, `testFile` reported
`UnixFileSystem.cpp:347 runtime error: null pointer passed as argument 1` — `StatMode` handed an empty path
to `stat64`. Following that line, every path in this file that is fed straight to the system was given a guard: `GetBooleanAttributes0`
(an empty path answers "no attributes at all"), `Access0`/`DirectoryOrFile` (answer false), `List0` (answer an empty list, the same kind of answer as when a directory
cannot be opened), `Rename0` (answer false), and `StatMode` itself (null answers false directly, covering the three call sites
together). **This is the second time aubsan caught "release all green, aubsan reports red"** — today is the third time.

**One thing recorded as it is**: `Canonicalize` is not on any cdl interface (it is a method of the internal `FileSystem`),
so tests cannot reach it. The half "an empty path is not canonicalize'd" is **covered by fuzz**. The unit test covers only the construction side.

### 6.159 `Pipe` and two channel abstractions: one end writes, one end reads (2026-11-01, same directory, 4 cases)

The fourth block of the socket family, and also the foundation of the `Channels` helper: **`IReadableByteChannel`**,
**`IWritableByteChannel`**, **`IPipe` + coclass `CPipe`**.

- The two channel abstractions follow Java's `ReadableByteChannel` / `WritableByteChannel`: read into the space left in the buffer,
  the buffer position advances with it, and when there is no content and the channel is waiting it waits, **the peer letting go answers -1**, and no room answers 0; what is written comes from
  the remaining part of the buffer, the position advances the same way, and writing with nothing remaining writes 0. `IsBlocking` is constantly true on this side (there is no multiplexer,
  consistent with Java's `Pipe.open()`), written as it is into the cdl comment.
- The two ends of `Pipe` **each answer their own surface**: the object `GetSource` hands back implements only `IReadableByteChannel`,
  and `GetSink` implements only `IWritableByteChannel` (the case pins this by asserting `IWritableByteChannel::Probe(source)`
  is nullptr); closing the write end is telling the read end "there will be no more content" (read gets -1), and closing the read end does not affect the write end.
- **One implementation that was gone around**: what `IOs::Pipe2` hands back is a string of descriptor arrays, and the reference relationship between element holding and array destruction
  cannot be taken over safely on the caller side (the first version used it as it was, and the test segfaulted directly). Changed to `pipe(2)` directly in this file, then
  `CFileDescriptor::New(fd, ...)` to wrap two descriptors — one thing needs to be paired only once, not in two places.

**Four cases** (`testSocketChannel` 13 → **17 cases**): both ends are there, they are not the same object as each other, each answers only its own surface,
`IsBlocking` is true, and close is idempotent; what is written in is read out from the other end (including the two boundaries "writing with nothing remaining writes 0" and "reading with no room reads 0");
after the write end is closed, the read end first reads what is already there, then reads -1; refusal of a null buffer / a null buffer / after close.

**All 3 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut148.py`): the peer letting go answers 0, `IsBlocking`
answers false, and **closing the write end does not really close the descriptor** (the read end then waits forever, caught in the form of hanging). The restored baseline is all green (17/17).

### 6.158 `DatagramChannel`: one datagram at a time, each carrying the other's address (2026-11-01, same directory, 5 cases)

The third block of the socket family: **`IDatagramChannel` + coclass `CDatagramChannel`** (`Bind`/`Connect`/
`IsConnected`/`Send`/`Receive`/`GetLocalSocketAddress`/`Close`/`IsOpen`). The ground truth is still ojluni's
`DatagramChannelImpl`: one datagram at a time, the receiving side has to get **who sent it**, and the sending side has to be able to name
whom it is sent to.

**One implementation detail that had to be gone around (written down)**: the **buffer forms** of `Recvfrom`/`Sendto` in the bridge accept only
**direct buffers** (`Linux::Sendto` goes through `GetDirectBufferPointer`; the pointer a heap buffer gives is bad, so the syscall
`EFAULT`s), and the buffer a channel on this side gets is not necessarily a direct buffer. Java's channel **copies** a heap buffer once and then sends;
this batch does the same — both send and receive **first go through a span of byte array**, and then carry back and forth with the buffer (after receiving, `Put` into the buffer, and its position
advances with that; after sending, `Get` out, and its position advances the same way, consistent with Java). The first version went through the buffer form directly, `Send` returned
`E_SOCKET_EXCEPTION`, and the case went red on the spot.

**Five cases** (`testSocketChannel` 8 → **13 cases**): on loopback, send first and then receive, and **the sender address that was received** is a
real port (not equal to the receiver's port); a buffer with no room answers 0 and "there is no sender", and **the datagram is still there** (the next ask
still gets it); a datagram past the room is **truncated** (10 bytes into a 4-byte buffer, answers 4 bytes "0123"); five kinds of refusal
(null buffer / null address NPE, an address of port 0 is IAE, binding again when already bound is ISE, every question after close is ISE); unbound answers "nowhere",
after binding it answers a real port, after `Connect` `IsConnected` is true, and after close it is false.

**All 3 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut147.py`): it receives anyway when there is no room (**hanging** —
exactly the consequence of not having that early return), sending does not advance the source buffer's position (changed to an absolute read byte by byte), and binding again when already bound is not refused.
The restored baseline is all green (13/13).

**Along the way**: `IDatagramPacket` has no coclass on this side. This file gives an internal implementation used only by the bridge
(address / port / the length received), invisible to the caller — what Java's `receive` answers is an address, not a packet.

### 6.157 `ServerSocketChannel`: the end that waits for a connection (2026-11-01, two places in the same directory, 3 cases in all)

The second block of the socket family: **`IServerSocketChannel` + coclass `CServerSocketChannel`**.

- `Bind(address)`: immediately after `IoBridge::Bind`, **`Listen(fd, 50)` follows** — Java's
  `ServerSocketChannel.bind` is exactly "bind and start waiting", not bind only and not wait (the first version missed `Listen`,
  and two cases went red on the spot); `Accept()` goes through `Os::Accept`, and **hands the connection it accepted to `SocketChannel`
  to adopt** (the new internal entry `SocketChannel::Adopt(fd, connected)`), so what comes back is a
  stream channel that is **already connected**, and can be read and written directly; `GetLocalSocketAddress` answers **empty** when not bound
  (Java is also null for an unbound channel. 0.0.0.0:0 is not invented here).
- Refusal: `Bind(nullptr)` → NPE; binding again when already bound → ISE (Java's AlreadyBoundException);
  `Accept` while not bound → ISE (NotYetBoundException); every question after close → ISE.

**Three cases** (`testSocketChannel` 5 → **8 cases**): the server binds on loopback at any port, the client connects,
and the channel `Accept` got really sends and receives at both ends; refusal while unbound and after close; the channel that came back "stands on the server's side"
(its local-end port equals the server's port, and the client's is another one).

**All 3 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut146.py`): bound but not waiting, what came back is marked
unconnected, and it accepts even while unbound. The restored baseline is all green (8/8).

**The toolchain pit a second time (the same place)**: after a new interface is added to the test directory, the generated header is not regenerated automatically. After running
`cdlc -gen -mode-client -split` by hand, the new `como.io.channels.IServerSocketChannel.h`
still has to be **explicitly included into the test** (a coclass header does not include the interface header on its behalf). This is the same family as what §6.155 recorded.

### 6.156 Blocking `SocketChannel`: the first block of the socket family (2026-11-01, new directory, 5 cases)

§7.18 recorded the whole socket/selector family as "this side has no channel implementation at all". Rechecking found **the foundation is thicker than recorded**:
`libcore::io::IoBridge` already has `Socket`/`Bind`/`Connect`/`Read`/`Write`/`Recvfrom`/`Sendto`/
`Poll`/`GetLocalInetSocketAddress`/`GetSocketOption`/`SetSocketOption`, and `CSocketOptions` is a registered
coclass — what is missing is **the channel layer**. This batch fills in the first block: **a blocking `SocketChannel`**.

- The new interface `ISocketChannel` + coclass `CSocketChannel`: `Connect`/`IsConnected`/`GetLocalSocketAddress`/
  `Read`/`Write`/`Close`/`IsOpen`. `Constructor()` takes a stream AF_INET socket (Java's
  `SocketChannel.open()`), `Connect` goes through `IoBridge::Connect` (blocks until connected or failed), and read and write go through
  `IoBridge::Read`/`Write` (**the bridge already carries Java's two agreements**: reading until the peer lets go answers `-1`, and a non-blocking empty read
  answers 0), and `GetLocalSocketAddress` goes through `IoBridge::GetLocalInetSocketAddress`.
- **One ordering corrected against the true value**: ojluni's `SocketChannelImpl.read/write` **judges a null buffer first** (NPE)
  and then judges closed/not connected; the first version judged the state in front, and the case went red on the spot (`Read(nullptr)` got ISE rather than NPE).
  After changing it to judge null first, all green. This line was also written into the order of the cdl comment.
- Refusal: `Connect(nullptr)` → NPE; `Connect` again when already connected → ISE (Java's AlreadyConnectedException);
  read or write while not connected → ISE (NotYetConnectedException); every question after close → ISE; connecting to a place where nobody is listening →
  `E_CONNECT_EXCEPTION` (Java's ConnectException, the code is in `como::net`).

**Five cases** (new directory `test/libcore/como/io/socketchannel`): real send and receive in both directions on loopback (the test side uses a POSIX
listening socket as the other end); already connected, and the channel's own local end; the peer letting go answers -1; five kinds of refusal; connecting where nobody is listening.
**All 3 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut145.py`): the state is judged before the buffer,
"already connected" is constantly true, and the peer letting go answers 0. The restored baseline is all green (5/5).

**Still missing, recorded as it is**: non-blocking (it needs a multiplexer), scatter/gather, socket options and half-close,
`ServerSocketChannel`/`DatagramChannel`/`Selector`/`Pipe`/`Channels` helper — this batch lands only on
the blocking surface of `SocketChannelTest`. The rest is still a functional gap, not a test gap.

### 6.155 Transfer between channels: `TransferTo` / `TransferFrom` (the core of 23 harmony methods, 2026-11-01)

§7.18 recorded `test_transfer*` (23 of them) as "no corresponding interface". This batch fills in two questions in this side's shape
(cdl 0.6.0): `TransferTo(position, count, target)` and `TransferFrom(source, position, count)`.

**One honest adaptation**: the two questions in Java take `WritableByteChannel`/`ReadableByteChannel` — which can be a
socket, a pipe, or another file channel; **this tree has only one kind of channel** (a file channel), so the parameter takes
`IFileChannel`, and the contract writes this down. Apart from that, the semantics follow Java's "file to file" branch:

- `TransferTo(position, count, target)`: read from position `position` here, write into **target's own position**
  (it advances by however much is written), and **the position here does not move**; reading to the end of the file advances only by what there is, and answering 0 when there is none at all.
- `TransferFrom(source, position, count)`: read from **source's own position** (it advances by however much is read), write into
  position `position` here, and **the position here does not move**.
- Refusal: target/source does not exist → NPE; either side closed → ISE; a negative position or count → IAE; this side cannot read, or
  target cannot write (and the reverse likewise) → UOE; the system refuses → IO.
- The implementation is a 64 KiB chunked loop of `pread`/`pwrite` (it does not depend on `copy_file_range`, which not every platform has).

**Four cases** (`testFileChannel` 19 → **23 cases**): a whole-span carry of file to file, and the positions on both sides (the source does not move, the target advances);
when the target position is not 0 it lands there (the `hhelo` place — the first version did not have this assertion, and **the mutation "the target is position 0" could not be caught**,
and it turned red only after it was added); reading from the source's position (the source advances, the target does not); a partial carry of the tail, and 0; an empty count carries 0; five kinds of refusal.

**All 3 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut144.py`): the target position is treated as 0, the end of the file answers 1,
and after reading out, the source's position is not advanced. The restored baseline is all green (23/23).

**One toolchain pit on record**: after a public `.cdl` is changed, **the generated header of the test directory is not regenerated automatically** (the custom command of `libcore.cpp`
judges by the timestamp of `${BIN_DIR}/libcore.so`, and deleting the product does not rerun it either). The compile reports, inside the test,
"IFileChannel has no TransferTo". Running `cdlc -gen -mode-client -split …` once by hand in that directory is enough;
when running the full suite, `libcore` is fully rebuilt first and then `make`, so it is not affected.

### 6.154 File locks: `IFileLock` and the channel's four lock questions (the core of 29 harmony methods, 2026-11-01)

§7.18 recorded `test_lock*` of `FileChannelTest` (15) and `FileLockTest` (8) / `FileChannelLockingTest` (6)
as "this side has no `IFileLock`". This batch fills it in:

- **`IFileLock`** (a new interface, `libcore/cdl/como/io/channels/IFileLock.cdl`): `IsValid`/`IsShared`/
  `Overlaps`/`GetPosition`/`GetSize`/**`Unlock`** — this last one is called `release()` in Java.
  This side cannot call it `Release` (every interface already has a reference-counting question `Release(HANDLE)`, and the generated header would collide),
  and the comment writes this down.
- **Four lock questions of `IFileChannel`** (cdl 0.5.0): `Lock()` (the whole file, exclusive, wait) /
  `Lock(position, size, shared)`/`TryLock()`/`TryLock(position, size, shared)`. The implementation goes through `fcntl`
  (`F_SETLK`/`F_SETLKW`, read uses `F_RDLCK`, write uses `F_WRLCK`, and running to the end of the file uses length 0).
- **One lock table inside the process** (key `(st_dev, st_ino)`, protected by a lock, and the container does not give it back). This is the stand-in for Java's
  `OverlappingFileLockException`: overlapping locks of the same process on the same file, and conflicts of "exclusive vs exclusive/shared",
  are all judged in this table, and answer `E_ILLEGAL_STATE_EXCEPTION` (the same code as the refusal of the closed state, written in the comment);
  two **shared** locks may coexist (Java is so). When `TryLock` hits another process holding it (`EACCES`/`EAGAIN`),
  it answers **empty** rather than waiting (Java's tryLock returns null).
- **Closing the channel lets its locks go** (Java likewise): `Close` clears that descriptor's entries in the table and `F_UNLCK`s the whole file;
  `IsValid` was therefore also changed to "it counts only while it is still in the table" — the first version looked only at its own flag, and still answered true after `Close`, one case red,
  and it went green only after the fix (this line is written into the case comment).

**Five cases** (`testFileChannel` 14 → **19 cases**): position and size of a whole-file lock (0 to the maximum of Long), `Unlock`
idempotent, five boundaries of `Overlaps` (adjacent does not count as overlap — `[2,5)` and `[5,6)`); neither the same run nor a run that crosses it
can get a second lock, and after it is let go one can be got again; two shared locks coexist while an exclusive lock is refused; a negative position / a negative size is refused, and after close
`IsValid` answers false and a new lock is no longer accepted.

**All 3 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut143.py`): overlap is not checked, shared locks are also mutually exclusive,
and the table is not cleared on close. The restored baseline is all green (19/19).

### 6.153 `Map` on the channel side: a file's read and write mapped into memory (the core of 10 harmony methods, 2026-11-01)

§7.18 recorded `test_map_*` of `FileChannelTest` (10 methods) as "mapping goes through `CDirectByteBuffer`, §6.143"
— but what §6.143 asks is the **buffer's own** three questions (force/isLoaded/load). **Mapping from the channel** had never been implemented
(`IFileChannel` has no `Map`). This batch fills it in:

- **`IFileChannel.Map(mode, position, size)`** (cdl version 0.4.0). `mode` is the three constants of Java's `MapMode`
  in its order: `0` read-only, `1` read-write (written into the file), `2` private (a write is seen only by this one mapping).
  The implementation goes through `mmap`: page-aligned (`alignment = position - position % pageSize`, `offset` is the position's offset within the page),
  and the mapping base plus offset is handed to `CDirectByteBuffer` — its three own methods already compute the in-page offset from the address itself
  (`mAddress % ps`), so a non-zero position and `Force` both line up.
- **Refusal** follows Java and this side's existing agreements: a mode that is not one of the three / a negative position or size / position plus size overflows /
  a size larger than one buffer can hold → `E_ILLEGAL_ARGUMENT_EXCEPTION`; writing wanted while the channel is not writable, or reading wanted while not readable →
  `E_UNSUPPORTED_OPERATION_EXCEPTION`; closed → `E_ILLEGAL_STATE_EXCEPTION`; `mmap` fails → `E_IO_EXCEPTION`.
  `size == 0` answers an empty buffer as Java does, and does not ask the system for memory.
- **Five cases** (`testFileChannel` 9 → **14 cases**): what a mapping reads is the file, and what is written back also goes into the file (read back from
  disk after `Force`); the first byte of a non-zero position is that byte of the file; writing a read-only mapping is refused (`E_READ_ONLY_BUFFER_EXCEPTION`),
  and a mode that wants to write and a mode that wants to read are each refused by one of the channel's abilities; after a private mapping is written, the file is unchanged; an illegal mode / a negative position / a negative size / an oversized size /
  after close, each is refused.
- **Two things recorded as they are**: the byte surface of read and write is on `IByteBuffer` (`IMappedByteBuffer` has only three questions), and the case says
  this layer plainly; **this side does not `munmap` when releasing a buffer** (`MemoryRef::Free` only clears the reference). The mapping lives until the process ends —
  Java unmaps by a cleaner. This tree does not have that mechanism. It is written in the comment, and only the path where construction fails falls back to `munmap`.

**All 3 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut142.py`): a private mapping is changed to shared, a read-write mapping
does not check whether the channel can write, and the position does not take part in alignment (it always maps from 0). The restored baseline is all green (14/14).

### 6.152 The three by-name forms of `SecureRandom`: they can be asked only after the provider layer has landed (2026-11-01)

After §6.145 filled in the supplier layer, the three forms of `SecureRandom`'s `GetInstance` had something that could be asked for the first time —
before that they were not "answering wrong", they **could not answer at all** (the provider table was empty). This batch adds three cases following harmony's
`testGetInstance*` of `SecureRandomTest` (`testSecureRandom` 9 → **12 cases**):

- `WhatIsAskedForByNameIsMadeByName`: `GetInstance("SHA1PRNG")` answers the algorithm and the supplier (`COMO`),
  and **every ask is a new working**, each taking entropy again, and the two strings differ (the `independent=different` of Java probe SR141);
- `WhatIsAskedForByItsSupplierIsMadeByIt`: both the form by supplier name (`"COMO"`) and the form by supplier object answer,
  and the form by object **answers back the very provider that was given in** (Java's `sameProvider=true`);
- `WhatNobodyOffersIsRefusedTheWayThisTreeDocuments`: nobody offers it, an empty name, a supplier name that does not exist,
  an empty supplier name, an empty supplier object — all `E_NULL_POINTER_EXCEPTION`. **This code was not picked at random**:
  the comment of `SecureRandomClass.cdl` had already written "Returns E_NULL_POINTER_EXCEPTION when no supplier offers
  the algorithm / when the name is nothing, when no supplier of that name is on the roll, or when
  that supplier does not offer the algorithm", and noted that on the Java side these are the three `NoSuchAlgorithmException` /
  `NoSuchProviderException` / `IllegalArgumentException`. **Judged by the existing written contract, not guessed from Java**.

**Ground truth**: the JDK 17 probe `/home/xilong/hd8t/tmp/gb140/SR141.java` (what each of the three forms answers, the exception names of the three refusals,
and whether two made by name are the same stream) — what differs from this side is **the code of the refusal**. That point follows the cdl text above, and is written in the case comment.

**One deployment filled in**: the static factories of `SecureRandom.h` are `COM_PUBLIC`, but the header had never been deployed (`bin/inc/como/security`
is empty, and there is no target `deploy_libcore_security_headers`). A new `libcore/inc/como/security/CMakeLists.txt`
(modelled on util) deploys `SecureRandom.h`, and adds the `como/util/Random.h` it depends on to util's deploy list;
the new target was added to the dependencies of `deploy_libcore_headers`.

**All 3 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut141b.py`): the first form does not look at the algorithm name (`NoSuchThing`
can be answered too), the second form does not look at the supplier name, and the third form does not keep the supplier that was given in (the `sameProvider` assertion is red).
The restored baseline is all green (12/12).

### 6.151 A channel's position, size, a limited capacity, and force on read-only, and `IsOpen` filled in (2026-11-01)

§6.144 took `IFileChannel` from 1 method to 10, and `testFileChannel` to 6 cases; this batch asks three more groups of the cases in
`FileChannelTest` that can still land on that method surface, and fills in one real gap along the way:

- **`IsOpen`**: Java's `FileChannel.isOpen()` **does not exist** on this side — after close, every question is refused, and the caller
  cannot "ask one sentence without having to catch an exception". Filled into `IFileChannel` by Java's semantics (after `Close` it answers false,
  and **does not refuse**), `cdl` version 0.2.0 → 0.3.0.
- **Position and size on three kinds of channel** (`test_position_ReadOnly`/`WriteOnly`/`test_size_Init`): the position of both a read-only and
  a write-only channel can be set, and advances after read/write; `GetSize` counts the file, not the channel; a new channel of an empty file answers 0.
- **A limited capacity and out of bounds** (`test_readLByteBuffer_LimitedCapacity`, `test_readLByteBufferJ_Position_
  BeyondFileLimit`): a five-byte file read with a two-byte buffer reads two bytes, and the position advances 2 (not 3 and not
  5); asking for nine more bytes after it is used up gets only three; **a positioned read past the end answers -1 and does not move the position**; a positioned write beyond the end grows the file
  from 5 to 9, and the position is still 5; after `SetPosition(11)`, writing one byte in order, the file grows to 12 and the position is 12.
- **force on read-only** (`test_forceJ_ReadOnlyChannel`): Java's `force` does not look at whether the channel can write
  (probe `FC141.java`: `roForce=ok`). This side likewise answers NOERROR.

**Ground truth**: the JDK 17 probes `/home/xilong/hd8t/tmp/gb140/FC141{,b}.java` line up one by one (`isOpen` before and after,
every question after close, `force` and position on read-only, the position of a write-only channel, limited capacity 2/5 and 3/9, out of bounds -1,
growth and position of a positioned write, a sequential write to 12). **One semantic is written in the test**: a channel's position **starts from where the descriptor was standing
at the time** (the same rule as Java), so after the test seeds with a raw `write()` it has to `lseek` back to 0 first — the first version did not rewind,
two cases were red, and it was my test that was wrong, not the implementation.

**All 4 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut141.py`): `IsOpen` always answers true,
`Force` adds "must be writable", `SetPosition` clamps the position to the file size, and EOF answers 0; the restored baseline is all green (9/9).

**Changing a public `.cdl` follows the old pit**: first delete each test directory's `libcore.cpp` and `_cdlc_generated_all.*`,
then rebuild `libcore` with `RPC_OVER_ZeroMQ_SUPPORT_Enable`/`COMO_WITH_STRESS_TEST` and deploy.

### 6.150 `ServiceLoader`'s own contract: five cases in a new directory (2026-11-01)

§6.149 made it a real loader from a nullptr stub, but nobody had asked its own contract. New directory
`test/libcore/como/util/serviceloader` (**5 cases**, `testServiceLoader`). The ground truth is
`java.util.ServiceLoader.java`: a loader is a **live view** — an implementation provided only after loading is still found,
one that has been withdrawn is no longer found, and every enumeration starts from the beginning.

Five cases: found in the order provided, what is found back can be asked as the service interface, and `Run` really runs that one;
**a loader made before loading can also see what is provided later** (Java is so), after withdrawal it cannot see it, and after providing again it can see it;
the first enumeration is used up, the second is still whole, `Reload` answers NOERROR and the view is as before;
a service nobody provides answers an empty enumeration, and `ToString` answers non-empty text; **different services do not bleed into each other** (one provided on `IRunnable`
is not answered as an implementation of `IServiceLoader`), providing "nothing" is refused (NPE), and withdrawing one that was never provided
is not an error; **providing the same implementation twice counts as only one**.

All 3 mutation groups turned red (`/home/xilong/hd8t/tmp/gb140/mut140l.py`): withdrawal does not take effect, services are not distinguished,
and the sentence "already provided, so do not register again" is removed (the third group was green in the first version — because no case provided the same implementation twice,
and it turned red only after one assertion was added. Written down).

### 6.149 The charset provider layer: `ServiceLoader` from a nullptr stub to a real loader (B177, 2026-11-01)

§7.16 recorded "four that need a `CharsetProvider` registered", and judged that "adding a globally replaceable
lookup in production code for one case is not the way". This round's recheck found both halves of that judgment have to change: **that lookup chain has been there all along** (`Charset::Lookup2`
`LookupViaProviders`, `AvailableCharsets` merges the charsets a provider gives, and recursion is stopped by a thread-local gate),
and **only one place is dead** — `ServiceLoader::Load()` is a **header stub** that returns nullptr, so the provider
table is always empty. After the loader was filled in, two of the four cases (the `*NormalProvider` family other than `testIsRegistered` and `testRegisteredCharsets`)
can be written, and the writing ran into **B177** again:

- **B177**: `ASCIICaseInsensitiveComparator::GetCASE_INSENSITIVE_ORDER()` is also a stub that returns nullptr.
  `AvailableCharsets` uses it to build that table, so the table is read **case-sensitively** (`containsKey("us-ascii")` answers false,
  Java answers true), and a provider that offers `us-ascii` is inserted as a **new key** rather than being blocked by the built-in one.
  The fix: delegate to `StringUtils::GetStringCASE_INSENSITIVE_ORDER()` — the existing implementation of the same Java constant,
  and the algorithm is the same as Java word for word (as-is → upper → lower, three steps). **Another copy was not written** (the first version wrote one of its own, and later found
  `StringUtils` already had it, and it was changed back to a delegation by "do not implement it twice").

**The implementation of `ServiceLoader`** (`libcore/src/como/util/ServiceLoader.cpp`, a new file): a registration table of "who was provided to
which service" (`AddService`/`RemoveService`, process-level, locked, and the container does not give it back). `Load(iid)` hands back a
loader that **implements both `IServiceLoader` and `IIterable`**, and `GetIterator` takes a snapshot afresh each time. **`IIterable` is
the half that is required**: `Charset::GetProviders()` is `IIterable::Probe(loader)` and then takes the iterator — the first version implemented
only `IServiceLoader`, so `Probe` was empty and the provider was never seen (the symptom: it is clearly in the registration table, and `ForName` just
cannot find it; a temporary probe that separated "the loader itself works / the `Charset` path does not work" is what located it). Java discovers implementations with
`META-INF/services`. This tree does not have that file convention. `AddService` is its way of registering.

**Four cases** (`testCharset` 25 → **29 cases**, on the test side `MockProvider : ICharsetProvider` + an iterator that holds only one
charset + an RAII registration guard):

- `AProviderOfOnesOwnSuppliesTheLookup`: `IsSupported`/`ForName` of four spellings all answer, the same instance,
  and the `mockCharset99` it does not know still answers `E_UNSUPPORTED_CHARSET_EXCEPTION`;
- `AProviderOfOnesOwnIsInTheTableOfAll`: the key exists in the table, and exists **case-insensitively** (that half of B177);
- `AProviderCannotShadowWhatThePlatformItselfSupplies`: a provider that offers `us-ascii` cannot block the built-in one
  (both the lookup and the table are "the built-in wins");
- `AProviderThatAsksAgainWhileItIsAskedIsNotAskedAgain`: a provider asks once more, inside its own answer, for the charset of the same name,
  and that nested time **does not ask the provider again** (Java's thread-local gate), and answers `E_UNSUPPORTED_CHARSET_EXCEPTION`.

**All 5 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut140k.py`): `GetCASE_INSENSITIVE_ORDER` answers
nullptr again (**this is the before-change comparison**), both the upper and lower steps of the comparator are removed (case-sensitive), `AddService` accepts and does not record,
the gate is removed (recursion to a stack overflow, rc=139), and the table's `Put` is changed to overwrite (the built-in is covered by the provider). The restored baseline is all green (29/29).

**One pit I stepped on myself (written down)**: the first version of the comparator used "a static raw pointer + an AutoPtr returned each time". The first map that used it,
once destructed, the reference count went to zero, the object was deleted, and the static pointer dangled — **running one case alone was green, and running two in a row was a segmentation fault**.
The final version delegates to `StringUtils` (it already holds a function-local static AutoPtr). The lesson is the same as before: **an order effect shows itself only when two cases
are run together**; when a global holds a shared object, use a `static AutoPtr` (inside the function), not a raw pointer.

### 6.148 The hand-built half of `isRegistered`: two cases that do not want a provider (2026-11-01)

§7.16 recorded "four that need a `CharsetProvider` registered". **The account was straightened first** (the recheck of this section corrected my
own first draft on the spot): what in `CharsetTest` really uses `SettableCharsetProvider` is the four of the `*Provider` family —
`testIsSupported_And_ForName_NormalProvider`, `testAvailableCharsets_NormalProvider`,
`testForName_DuplicateWithBuiltInCharset`, `testForName_withProviderWithRecursiveCall`;
they **still need a replaceable provider lookup** (Java takes it from `ServiceLoader`, and harmony relies on its own
`SettableCharsetProvider`). **And `testIsRegistered` and `testRegisteredCharsets` do not want a provider**:
ojluni's `Charset.isRegistered()` is `!name.startsWith("X-") && !name.startsWith("x-")`
(`Charset.java:743`). This library's `Charset::IsRegistered` was already implemented that way (`Charset.cpp:652`),
and the registration-table half was already covered name by name by `WhatBeginsWithAnXIsNotRegistered`; what this round adds is only
the half "a hand-built mock also answers by the name rule".

One case added (`testCharset` 24 → **25 cases**, `ASupplierBuiltByHandAnswersTheNameRuleToo`):
`MockCharset("mock")` answers registered, `"X-mock"` and `"x-mock"` answer not registered, and `"moxk"` (the letter in the middle)
answers registered. **The implementation was not changed** (the rule was already there), and **the provider layer was not brought in**; the four that really need a provider
are left as they are in §7.16.
### 6.147 A read-only output buffer: the core of eight *Exception variants, one case at each of two entries (2026-11-01)

The last kind left of §7.17 — `testDecodeCharBufferByteBuffer*Exception` and
`testEncodeCharBufferByteBuffer*Exception` — harmony's helper only asserts "throw a
RuntimeException". The real contract is Java's `ReadOnlyBufferException`: **a working must not write into a buffer that does not accept
writes**. The four entries on this side (the step and `Flush` of decode/encode) already all check
`IBuffer::IsReadOnly` and answer `E_READ_ONLY_BUFFER_EXCEPTION`, but **they had never been asked once from the outside**.

Two cases (`testCharsetCoder` 39 → **41 cases**): one each for the decoder and the encoder. First ask "take one step into a read-only buffer" and it is refused,
then ask "Flush into a read-only buffer" and it is refused (before Flush, take one step to ST_END with a writable buffer, otherwise the reason for the refusal would
become the wrong state). **All 4 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut140j.py`, one check removed at each of the four entries);
two of the groups also turn red the existing `AReadOnlyResultIsRefusedRatherThanWrittenThrough` —
what that one guards is `CoderResult` itself, and together with the two new cases it pins the whole family "it was read, but writing is not allowed". The restored baseline is all green (41/41).

### 6.146 The parameters of a coder constructor: one refusal that was missing (B176, 2026-11-01)

§7.17 recorded that "the constructor-parameter checks of `testCharsetDecoder(Charset,float,float)`" were still one step short. The foundation
(the `RecordingDecoder`/`RecordingEncoder` of §6.139) was ready. This batch migrates harmony's
`testCharsetDecoder` and `testCharsetEncoderCharsetfloatfloat` into two cases (`testCharsetCoder`
37 → **39 cases**), and caught a real gap along the way.

**B176**: both constructors already had the refusals `average <= 0` and `max <= 0`, and **the only thing missing was Java's
"refuse when average is greater than max"** — `new CharsetDecoder(cs, 3, 1)` in ojluni is
`IllegalArgumentException` (the branch `!Charset.atBugLevel("1.4")`; under the default bug level the check is on),
and this side accepted it and made a working. The fix: one line on each side, `average > max → IAE`.

**Each of the two cases asks five groups of parameters once** (ground truth is the ojluni text): a normal value (1/3) answers the charset and the two numbers;
the decoder **accepts one with no charset** (Java is so), and the encoder **refuses** (when it is built it has to check that the replacement is legal,
and without a charset there is no decoder available → NPE, exactly the answer that B174 fixed); `0`/`-1` each go through both positions,
and `3/1` is `E_ILLEGAL_ARGUMENT_EXCEPTION` in every case. The decoder's default replacement is U+FFFD.

**One duplicate cleaned up along the way**: the three-argument constructors of the two recording classes had already been written at §6.139 (the encoder side of the `testImpl*` batch
used them). The first insertion collided with "cannot be overloaded", and the extra copy I had written was removed.

**All 4 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut140i.py`): one new check removed on each side
(**this is the before-change comparison**), the decoder changed to refuse an empty charset, the encoder changed to accept an empty charset
(the latter two groups also turn red B174's `WhatADecoder/EncoderRefusesToBeBuiltWith`, which shows those two existing cases
also guard the same semantics). The restored baseline is all green (39/39).

### 6.145 The supplier layer of `SecureRandom`: one working of the platform's own (2026-11-01, §8.0-1 closed)

§8.0-1 had recorded: in this tree `SecureRandom` **cannot be made even once** — `GetDefaultPRNG` first asks whether any
provider offers `CSecureRandom`, and the provider table starts empty, with neither an `IProvider`/`IProviderService`
implementation nor any `SecureRandomSpi` implementation. This batch fills in that whole layer (**feature development**). Six contracts that had been
`GTEST_SKIP` all along really run from then on.

**Three things added (all in `libcore/src/como/security/cca/DefaultProvider.cpp`)**:

1. **One SPI implementation**: `Sha1PrngSpi : SecureRandomSpi`. The way it works is a **SHA-1 PRNG** (the working's name is
   `SHA1PRNG`, the same name as that Android one): the state is twenty bytes, and `engineNextBytes` does `state = SHA1(state)` per block
   and then hands it over; `engineSetSeed` **replaces** the state (it does not add on) — this is where "the same seed run twice produces the same string,
   and reseeding starts over" comes from; `engineGenerateSeed` takes real entropy from `/dev/urandom` (when it cannot, it falls back to
   the clock + the state mixed through SHA-1), and **does not move the stream**. The SHA-1 implementation is written in this file (the tree has no SHA-1 that can be linked;
   the one libzmq carries does not go into libcore). It is the compression function of FIPS 180-1.
2. **Two implementations of `IProviderService` and `IProvider`** (ordinary classes, not coclasses):
   `CryptoProviderService` (type `CSecureRandom`, algorithm `SHA1PRNG`, `NewInstance` makes
   a new `Sha1PrngSpi` each time) and `CryptoProvider` (name `COMO`, one service in the service set).
3. **One default registration**: the first time `Providers::CurrentProviderList()` makes an empty table, it calls
   `RegisterTheDefaultProvider(roll)` — Java's practice is also "the table is born already carrying the platform's own supplier".

**One foundation filled in along the way**: the abstract base class `SecureRandomSpi` had never had `COMO_INTERFACE_IMPL`
(there had never been a subclass, so it could not be linked). It was added in `SecureRandom.cpp`.

**Criterion**: `testSecureRandom` 6 → **8 cases** (the six that had been skipped all along had **`GTEST_SKIP` removed and were changed to hard assertions** —
a tree whose supplier is gone should go red here, not quietly pass 0 cases; two more added: `GenerateSeed` **does not move the stream**
(two twins of the same seed, one takes a seed in the middle, and the two strings must be the same afterwards), and `GetProvider`/`GetAlgorithm`
answer `COMO`/`SHA1PRNG`).

**Fuzz caught a real defect on the spot (B175)**: in the first full-suite round, `testBugHuntLibcoreArgs` reported
`FAULT CSecureRandom ISecureRandom::GenerateSeed given INT_MAX: did not answer at all` —
`EngineGenerateSeed` did `new Array<Byte>(2G)` directly for INT_MAX, and the process stuck on allocation/filling and did not answer
(Java answers OOM for a row of this kind). The fix: a seed row over **16 MiB** answers `E_OUT_OF_MEMORY_ERROR`,
and allocation failure answers the same code; the criterion `ARowThatCannotBeMadeIsRefusedRatherThanAttempted`
(`INT_MAX` is refused and does not write `seed`, `1 << 20` is done as usual and the length is right), and fuzz went from 1 FAULT case to 0
(6120 calls). **All 4 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut140h.py`): not registering the provider → all eight cases red;
`SetSeed` changed to add on rather than replace → the three cases of the same seed / reseed / not moving the stream are red; `NextBytes` does not advance the state →
"two calls differ" is red; the algorithm answers an empty string → the first four cases are red. The restored baseline is all green (8/8).

**One out-of-bounds of the new code itself (aubsan caught it on the spot)**: the constructor of `Sha1PrngSpi` wrote a 20-byte clock digest into
`material + 20`, and that buffer was only 32 bytes — 8 bytes past it were written into adjacent stack memory (the release tree ran as usual,
and aubsan reported `stack-buffer-overflow WRITE of size 1 in Sha1Of`, the stack pointing straight at `SeedFromTheClock`).
After the buffer was changed to 40 bytes, both trees are clean. **This is the second "release all green, aubsan reports red" of the day** — running both trees
is not a formality.

**A boundary recorded as it is**: this working **is not a cryptographically provable safe source** (the state relies only on SHA-1 iteration, with no
proof of HMAC_DRBG); its contract is consistent with SHA1PRNG, and the purpose is to let the class `SecureRandom` be usable and
the contract be kept, not to replace OpenSSL. Likewise, recorded as it is: `engineSetSeed` keeps the state when **the seed is empty**
(the no-argument constructor of `SecureRandom` walks an empty seed once), which is the same as Java's SHA1PRNG.

### 6.144 Read and write filled in on the channel side: `IFileChannel` grew from 1 method to 10 (2026-11-01)

`IFileChannel` originally declared only `Close` (the comment said "added after read and write are filled in on the channel side"),
and `FileChannelImpl::Open` was two stubs that return nullptr — the channel layer had never been asked. This batch fills it in:
**a new coclass `CFileChannel`** (`Constructor(fd, readable, writable, append)`), nine new methods of `IFileChannel`:
`Read` / `Read` (positioned) / `Write` / `Write` (positioned) / `GetPosition` / `SetPosition` / `GetSize` /
`Truncate` / `Force`; both forms of `FileChannelImpl::Open` were changed to really construct it. Locking, transfer between channels, and mapping are still not declared
(mapping goes through `CDirectByteBuffer`, §6.143). New directory `test/libcore/como/io/filechannel` (**6 cases**).

**Ground truth (JDK 17 probes `/home/xilong/hd8t/tmp/gb140/FC140{,b}.java`, lined up one by one)**: a new channel's position is where the fd was
at the time (a newly made random-access file is 0); writing 5 bytes answers 5, position 5, size 5; reading again when full (**no space**) answers **0**
(not -1); **a real EOF (there is space) answers -1**; a positioned read/write does **not move** the channel's own position; a positioned write out of bounds grows the file;
if `truncate` gets smaller, the file gets shorter and **the position is clamped to the new end**, and if it gets larger, nothing moves; a negative `position`/`truncate` answers
`IllegalArgumentException`; after close, every question answers `ClosedChannelException`, and **a second Close has no effect**;
writing a read-only channel, and reading a write-only channel, answer `NonWritable/NonReadableChannelException` (on this side both are uniformly
`E_UNSUPPORTED_OPERATION_EXCEPTION`, and the close family is uniformly `E_ILLEGAL_STATE_EXCEPTION` — consistent with the
existing comment of `Close`); **an append channel writes at the end every time**, and after the write the position = the end + the number written.

**Two choices in the implementation (written into the comment)**: read and write go through `pread`/`pwrite` rather than the fd's offset, so two channels can each
stand at their own position; append does not look at the position `SetPosition` set, and asks the size first every time.

**Build pits stepped on along the way (all written down)**: adding a coclass is the whole chain "CDL → generate → implementation class":
(1) `interface IFileChannel;` written inside a coclass of `namespace como::io` **cannot be parsed** to the name `como::io::channels`,
and one sentence `interface como::io::channels::IFileChannel;` has to be added at file scope in io.cdl (`IDirectBuffer`
is done this way); (2) the implementation header has to include the generated header **`como.io.channels.IFileChannel.h`** (named by namespace,
not `como.io.IFileChannel.h`); (3) in the generated header, `_CFileChannel` needs the `using` of `SyncObject` and `IID_IFileChannel`,
or the `Coclass(...)` macro expansion reports "expected class-name"; (4) the implementation header must include
`como.io.IFileDescriptor.h` (the generated cpp carries only my header, and `AutoPtr<IFileDescriptor>` needs the complete type);
(5) **the generated `_como_io_CFileChannel.cpp` has to be added by hand to the generated-source list of `libcore/src/CMakeLists.txt`**,
or the link reports `_CFileChannel::New` / `GetCFileChannelClassObject` undefined (the same pit as the §6.136 batch);
(6) **after a public `.cdl` is changed, the generated products of the test directories are all stale**. Before running the full suite, `find $OUT_PATH/test -name libcore.cpp
-delete` and `-name '_cdlc_generated_all.*' -delete`.

**All 6 mutation groups turned red** (`/home/xilong/hd8t/tmp/gb140/mut140g.py`): a read does not advance the position → the position assertion is red;
a positioned read is changed to walk its own position → it reads the whole span rather than that span; append does not look at the end → it writes at 0; truncate does not clamp the position;
EOF answers 0 → red; close does not check → red. The restored baseline is all green (6/6). **After the new coclass was added, testLlmDevice was run by hand, 16/16**
(the case that picks a coclass at random and calls a method; it must be checked every time a coclass is added).

### 6.143 The three questions of `MappedByteBuffer` had never been asked: force / isLoaded / load on a real mapping (2026-11-01)

Source: harmony `java/nio/MappedByteBufferTest` (5 methods: `test_force` / `test_load` /
`test_position` / `testEmptyBuffer` / `testasIntBuffer`). New directory
`test/libcore/como/io/mappedbytebuffer` (**3 cases**, `testMappedByteBuffer`). **The implementation was not changed**
(three cases all green on the first try — this kind is a faithful port of that Android ojluni copy, the behavior was already right, and nobody had ever asked).

**Why it could not be asked before**: the three methods of `MappedByteBuffer`'s own (`Force` / `IsLoaded` / `Load`)
have no coclass, and had never been named by any test; the channel side is a **stub left on purpose** (`IFileChannel` declared only
`Close`), and the shape Java reaches through `FileChannel.map` has no entry here. What this batch walks is `CDirectByteBuffer`
(a coclass, the constructor takes `cap / address / fd / isReadOnly`, and the comment says plainly **fd may be null**): the test itself
`mmap`s a temporary file of two pages, and hands the address and the descriptor to it — the three methods then run against a **real mapping**
(`msync` / `mincore` / `madvise` are all real).

**Three cases**:

- `ARealMappingIsWalkedForcedAndAskedAbout`: the capacity is the size of the mapping; `Get(0)` and `Get(pageSize)`
  answer the byte each page was filled with; `Put(0,'x')` lands in the mapping (the test's own pointer can see it); after `Force()`,
  **a `pread` from the file side reads 'x' back too**; after `Load()`, `IsLoaded()` answers **true** (Load touches every page).
- `TheThreeOwnQuestionsRefuseABufferNoFileStandsBehind`: on a direct buffer whose fd is null, all three questions answer
  `E_UNSUPPORTED_OPERATION_EXCEPTION` (Android's `checkMapped`), and the mapping is untouched.
- `WithoutAnAddressTheThreeOwnQuestionsAreNoOps`: a buffer that has an fd and an address of 0 has all three questions as an early-return
  success (`IsLoaded` answers true) — Java likewise answers straight for "a mapping with no page behind it".

**4 mutation groups** (`/home/xilong/hd8t/tmp/gb140/mut140f.py`): the refusal of a null fd removed → red;
`IsLoaded0` always answers false → red; the early return of no address removed → red (`mincore(0)` gets asked). **One group is equivalent
(recorded as it is)**: removing the `msync` sentence inside `Force` is **not red** — `pread` goes through the page cache, and a dirty page of a `MAP_SHARED`
mapping **is** that page of the page cache. Whether msync happened is not visible inside the process (what it affects is whether it is on disk after a crash,
not whether it can be read). The assertion is kept: it still pins the half "Put lands in the shared mapping" (if the mapping is not
shared, or the write did not land, what `pread` answers is still 'a').

**Along the way**: the three headers `Buffer.h` / `ByteBuffer.h` / `MappedByteBuffer.h` were added to the deploy list
(`libcore/inc/como/io/CMakeLists.txt`), the same practice as `CharsetDecoder.h` of the charset batch.
The first version tried to derive `MappedByteBuffer` directly on the test side, and ran into the **twenty-six** pure virtual hooks that `ByteBuffer` leaves to the concrete side
(six types × four Unchecked pieces + `_Get`/`_Put`). After switching to the coclass,
not one hook has to be written.

### 6.142 The other half of the illegal-state family: the facade can be called from any state (2026-11-01)

Source: `testDecodeFacadeIllegalState` / `testDecodeTrueIllegalState` /
`testDecodeFalseIllegalState` of `CharsetDecoderTest`, and the three of the same name in `CharsetEncoderTest` (six methods).
`testCharsetCoder` 35 → **37 cases**. The implementation was not changed (all green on the first try).

**Distinguished as it is**: the combinations of the stepwise half (a true step may follow a true step / a false step, a false step may follow only a false step, and after flush both steps refuse)
**are already covered by the existing cases `WhichStepMayFollowWhich` / `WhichEncodeStepMayFollowWhich`** (inside the 3 mutation groups they
go red too). What this batch fills in is the half that was missing:

- **The facade (the one-shot `Decode(bb)` / `Encode(cb)`) can be called from any state**: just made, just finished one true step,
  just flushed — the facade `Reset()`s first on the way in (the same shape as Android's `decode(ByteBuffer)`: on empty input it does **not** reset
  and returns early. This side is the same word for word, and does not count as a deviation);
- **The state after the facade has finished is FLUSHED**: one more false step (`endOfInput=false`) answers
  `E_ILLEGAL_STATE_EXCEPTION` — the group "just after decode facade" in harmony's `testDecodeFalseIllegalState`
  is exactly this.

**3 mutation groups** (`/home/xilong/hd8t/tmp/gb140/mut140e.py`) all turned red: the state check of stepwise on each side removed once
(the new cases and the existing cases red at the same time), and the `Reset()` sentence inside the decoder facade removed (even the GB18030 fixture goes red — the facade calls stepwise over and over
inside the loop, and without a reset the second round is ISE). The restored baseline is all green (37/37).

### 6.141 The three unmappable levels of stepwise, malfunction, and "cut off in the middle": the third batch on the mock foundation (2026-11-01)

Source: the `testDecodeCharBufferByteBuffer{Unmapped,Malformed,}Exception` family of `CharsetDecoderTest`
(12 methods, four shapes × `endOfInput` true or false × a read-only input). `testCharsetCoder` 32 → **35 cases**.
The implementation was not changed (this batch was all green on the first try).

Three cases (`AnUnmappableStepIsRefusedSkippedOrReplaced` / `ALoopThatAnswersAnErrorIsAMalfunction` /
`AStepThatRunsOutMidwayWaitsThenAnswersMalformed`):

- **The three levels of unmappable go through the stepwise entry** (the existing `MalformedInputIsRefusedSkippedOrReplaced` goes through the one-shot
  facade. The malformed side has had it for a while, and the unmappable side had not — the decoders of the six required charsets can decode every legal sequence,
  and a real charset cannot make an unmappable decode. Only a mock can). `DecodeLoop` of `RecordingDecoder` gained
  `mLoopMode`: `"unmap"` **does not take** 0x01 when it sees it, and answers `UnmappableForLength(1)` (first an absolute `Get(pos)` to look,
  then decide, so when the driver skips it lands exactly on it); `"malfunction"` answers `E_ILLEGAL_ARGUMENT_EXCEPTION` when it sees 0x03;
  `"lazy"` answers underflow in place. REPORT: answers unmappable, and what has already been written is kept; IGNORE: skip, and it still works on a read-only input buffer
  (a read-only input is not written, and Java allows it too); REPLACE: the replacement is written at that place.
- **`DecodeLoop` answered an error → `E_CODER_MALFUNCTION_ERROR`** (Java's `CoderMalfunctionError`).
- **Cut off in the middle**: UTF-8's `61 e0` answers underflow and waits for the rest when `endOfInput=false` (`a` has already been written),
  and the same byte answers malformed when `endOfInput=true`. **The second half (the lazy mock) pins the driver's own fallback**:
  "answered underflow but input is still left, and the end has been reached → what is left is malformed" — the ICU decoder itself records e0 as
  pending and answers malformed itself when the end is reached, so only the lazy mock walks that branch of the driver (the first version of the mutation not turning red exposed
  this, and it turned red after the lazy half was added).

**One pit of the test itself (written down, the cost was half a round)**: `String` **has no `operator==`**, but it has `operator const char*` —
`mLoopMode == "unmap"` compiles, and what it actually is is a **pointer comparison that is constantly false**. The symptom is that neither mode fires (in the output 0x01 was written out
as a character, and malfunction answers NOERROR). Use `Equals("...")` in every case.

**3 mutation groups** (`/home/xilong/hd8t/tmp/gb140/mut140d.py`) all turned red: the branch where unmappable uses the wrong action
(`action = mUnmappableCharacterAction` changed to take the malformed one), malfunction is swallowed (that `FAILED(ec)`
guard removed, **the way it goes red is rc=139** — result was not written and is then dereferenced, which is exactly why that check cannot be left out), and "still left at the end
does not count as malformed" (caught by the lazy half). The restored baseline is all green (35/35).

### 6.140 The parameter checks of two constructors, and one defect of "a null pointer while asking legality" (B174, 2026-11-01)

Source: `CharsetDecoderTest.testCharsetDecoder` and `CharsetEncoderTest.testCharsetEncoderCharsetfloatfloat(byteArray)`
(the two sets of constructor parameter checks). `testCharsetCoder` 30 → **32 cases**. This batch **caught and fixed one defect (B174)**.

**Two cases** (`WhatADecoderRefusesToBeBuiltWith` / `WhatAnEncoderRefusesToBeBuiltWith`):

- Decoder: the two numbers given are the two numbers it answers; **it can also be made with no charset** (`GetCharset` answers null — Java is so,
  and only a place that uses the charset refuses); four groups of non-positive average and maximum each refuse once (Java refuses the same four);
  **an average larger than the maximum is not refused** (that group is commented out in harmony, and Java does not refuse it either).
- Encoder: the replacement made by the four-argument form is the replacement it answers; a replacement that is not there / empty / longer than the maximum each refuses once; average and maximum
  the same four groups; **an encoder with no charset is refused at this construction step** (Java answers NPE on the same road).

**B174 (evidence before the change: an rc=139 segmentation fault)**: `CharsetEncoder::Constructor(null, …)` walked into
`ReplaceWith → IsLegalReplacement`, and there `cs->NewDecoder(dec)` called a virtual function on a null charset —
**the whole process died on the spot**. Java's `isLegalReplacement` also takes `charset().newDecoder()`, and what it answers is NPE.
Two places fixed:

1. `IsLegalReplacement`: if the charset is not there, answer `E_NULL_POINTER_EXCEPTION` (and, along the way, catch the answer of `NewDecoder`,
   and do not walk on when `dec` is null either).
2. The **comma writing** inside `ReplaceWith` (`if (IsLegalReplacement(...), !legal)`) throws away the whole answer of "asking legality"
   and judges by an uninitialized `legal` — running the first place alone after the fix, what the constructor answered was
   `como::E_ILLEGAL_ARGUMENT_EXCEPTION` (0x80000002) rather than NPE, and that half is what caused it. Changed to catch the
   answer first, and on failure hand it back as it was. **"A comma writing that drops an ECode" is the Nth time it has been met in this project**. Both halves of this one have to be
   fixed together before it lines up with Java.

**5 mutation groups** (`/home/xilong/hd8t/tmp/gb140/mut140c.py`): the decoder's average is not checked → red; the encoder's average is not checked → red;
the null-charset check removed → **rc=139 (the original defect reproduced)**; the legality answer dropped again → red (it answers IAE back).
**One group is equivalent (the fifth time "there is another layer underneath" has been met)**: the encoder's maximum not being checked is green — when `max ≤ 0`, the replacement `'?'`
(length 1) is necessarily stopped once more by `len > max` of `ReplaceWith`, and the four-argument constructor always answers IAE on the public surface;
what really guards the sentence "the maximum must be positive" is that layer, not the sentence in the constructor. The restored baseline is all green (32/32).

**Binaries of the same family all green**: testCharset 24/24, testInputStreamReader 8/8, testCodingErrorAction 3/3
(`CharsetEncoder.cpp` is a file shared by the ICU encoder, and changing it has to bring these three along).

### 6.139 The `testImpl*` family: a decoder and an encoder derived on the test side, pinning the six hooks (2026-11-01)

Source: `testImplFlush` / `testImplOnMalformedInput` /
`testImplOnUnmappableCharacter` / `testImplReplaceWith` / `testImplReset` of `CharsetDecoderTest` and `CharsetEncoderTest` (five on each side). Those ten harmony
methods are themselves nearly a no-op (derive a mock, call the hooks once, assert that the default `implFlush` answers UNDERFLOW); this batch takes their
**core that has content**: when the base class is driven on the public surface, **it really does hand the right thing to the hook at the right moment**. `testCharsetCoder`
28 → **30 cases**.

**Foundation on the test side** (the same practice as deriving `Charset` in §6.113): `RecordingDecoder : CharsetDecoder` and
`RecordingEncoder : CharsetEncoder`, each implementing the pure virtual `DecodeLoop`/`EncodeLoop` (one byte ↔ one character),
and all six `Impl*` hooks changed to note in one log "who was called with what". For this, the three headers `CharsetDecoder.h`,
`CharsetEncoder.h`, and `CoderResult.h` were added to the deploy list (the COPY of `libcore/inc/como/io/CMakeLists.txt`
— the classes were already `COM_PUBLIC`, and only the headers had not reached inc).

**Each of the two cases walks one whole chain** (set the replacement and the two actions → what is asked back is what was newly set → one step of encode/decode →
Flush → Reset), and then asserts that the whole log is the same word for word (such as the decoder `R%;Mi;Ur;l1;f;z;`).

**One asymmetry pinned along the way (checked word for word against Java)**: **the encoder's constructor walks the default replacement `?` through
`ReplaceWith` once** (the log has one extra leading `R3f;`; Java's three-argument constructor forwards to the four-argument one, and `replaceWith` is where it lands);
**the decoder's constructor writes the default replacement U+FFFD straight into the field, and does not go through the hook** (Java is the same). Both were written into the case comments,
so a later person does not fix it as an inconsistency.

**5 mutation groups** (`/home/xilong/hd8t/tmp/gb140/mut140b.py`) all turned red: `ImplReplaceWith` removed inside the decoder's `ReplaceWith`,
`ImplOnMalformedInput` removed inside `OnMalformedInput`, `ImplReset` removed inside `Reset`,
`ImplReplaceWith` removed on the encoder's construction path, `ImplOnUnmappableCharacter` removed inside `OnUnmappableCharacter`
— the first two groups also turn the real cases of the ICU decoder red along with them (`CharsetDecoderICU::ImplReplaceWith` is exactly where a new replacement is sent into the ICU callback),
which shows the hook is not only a notification. The restored baseline is all green (30/30).

**What is left of §7.17**: the eight `testDecodeCharBufferByteBuffer*Exception` (a read-only output buffer and an input of "half a character")
and the constructor-parameter checks of `testCharsetDecoder(Charset,float,float)` — the latter now has
the foundation `RecordingDecoder`, and can be done in the next batch.

### 6.138 Two gaps of GB18030 and the encode direction: the close of the mapping table (2026-11-01)

The second half of §6.110 migrated each charset's own samples. This batch fills in the three blocks that were left (`testCharsetCoder` 24 → **28 cases**):

- **GB18030** (harmony's `GBCharsetDecoderTest`/`GBCharsetEncoderTest`, not one place of which had been asked before):
  the bytes of `" buffer"` are the same as the single-byte family; three levels of the same sample with `0xD8` in front (REPORT answers
  `E_MALFORMED_INPUT_EXCEPTION` / IGNORE skips it / REPLACE writes one U+FFFD);
  `U+611B` is the two bytes `90 db`, `U+9FA6` is the four bytes `82 35 8f 33`, and both the encode and the decode direction line up.
  Ground truth is taken from desktop JDK 17 (probe `/home/xilong/hd8t/tmp/gb140/CS140.java`). The GB18030 mapping on both sides
  is ICU semantics, the same byte for byte.
- **The full encode-direction table of the single-byte family** (`ASCIICharsetEncoderTest.testEncodeMapping`): the decode direction
  0x00–0xFF was already asked in §6.110, and the encode direction was not. Now every code point of US-ASCII's 0..0x7F and of ISO-8859-1's
  0..0xFF encodes to that one byte of its own; "the first code point that does not fit" (0x80 / 0x100) answers
  `E_UNMAPPABLE_CHARACTER_EXCEPTION` under REPORT — it is unmappable, not malformed, and the half of the charset-directory cases where the convenience encode
  replaces with `?` already exists. Building the input used the new helper `CharsOfString(String)`:
  `CharsOfText` accepts only `const char*`, and code point 0 cannot get through (a C string ends at NUL).
- **How many bytes one character is, per charset** (the `testSpecificDefaultValue` family): US-ASCII and ISO-8859-1
  are 1/1, and the three UTF-16s are 2/2 — one `Char` in this library is a whole code point, so UTF-16 is 2 rather than the 4 Java
  counts by code unit. UTF-8's max=3 was already pinned in §6.110; GB18030's avg/max comes from the ICU converter and is an implementation value,
  not a semantic value (desktop JDK's GB18030 answers 4/4, from its own converter). Only 1 ≤ avg ≤ max is asserted.

**No defect was caught**: four cases all green on the first try. 4 mutation groups (`/home/xilong/hd8t/tmp/gb140/mut140.py`) all turned red:
a one-shot `Encode` swallowing a refused character (`return cr->ThrowException()` changed to answer NOERROR) was caught by the full encode table;
the last `Flip` removed was caught by the mapping family; avg plus one was caught exactly by the byte-count case;
`TranslateCodingErrorAction` turning IGNORE into REPLACE was caught by the bad samples of GB18030 and UTF-8 at the same time.
The restored baseline is all green (28/28).

**Two runs the mutation script wasted on itself (written down as usual)**: the first version's judgment used `--gtest_brief=1`, which swallows gtest's
summary line, and the four groups' "RED" was actually a broken judgment (even the restored baseline was reported NOT GREEN, and that is what exposed it); the second version's environment
did not set `LIB_PATH`, the runtime looks for libcore.so by cwd, and running from the script directory was rc=139 in every case — the same pit as the early one, "the first
como thread SEGVs in Thread::Init". Both were corrected, and a trustworthy result was got only on the third time.

**An inventory along the way (no new cases opened)**: six exception-class tests left unmentioned in harmony's `java/nio/charset` directory
(`CharacterCodingExceptionTest` and so on, 3–4 methods each) test the shape and serialization of Java exception classes
(`instanceof`, `getCause`, `testSerialization*`). What corresponds on this side is an ECode value, not a class.
The `getInputLength` half is already covered by the `CoderResult` cases of §6.110 — recorded as not applicable,
and not migrated.

### 6.137 The factory of `ByteBuffer` gained the metadata side (`CByteBufferFactory`, 2026-10-31)

The byte copy of §6.136, filled in with the same structure (`testTypedBuffers` 22 → **23 cases**):

- `libcore/cdl/como/io/IByteBufferFactory.cdl`: `Allocate`, `AllocateDirect`, `Wrap`×2;
  `coclass CByteBufferFactory` in `io.cdl`;
- `ByteBufferFactory` (a hand-written class) changed to `public Object, public IByteBufferFactory`, four instance methods added,
  and `COMO_INTERFACE_IMPL_1` in `ByteBufferFactory.cpp`;
- `libcore/inc/como/io/CByteBufferFactory.h` (the two-part form of `CFile.h`) + `COMO_OBJECT_IMPL` of `io.cpp`;
- `_como_io_CByteBufferFactory.cpp` added to the generated-source list of `libcore/src/CMakeLists.txt`.

**Two places filled in preventively in the same batch** (the same shape as the char copy, what `bug_hunting/libcoreargs` caught when pointed at char):

- `ByteBuffer::Wrap(Array<Byte>, off, len)` and `Wrap(Array<Byte>)`, given a **null array**, used to walk all the way to
  `GetLength()` (a segmentation fault). They now answer `E_NULL_POINTER_EXCEPTION`.

**Criterion** (`WhatTheMetadataMakesOfAByteBuffer`, all compared against JDK 17):

- `Allocate(4)`: capacity/position/limit `4/0/4`, `IsDirect` answers false;
- `AllocateDirect(4)`: `4/0/4`, `IsDirect` answers **true** (really allocated off the heap);
- `Wrap(byte[]{1,2,3,4,5}, 1, 2)`: capacity 5 (the whole array), position 1, limit 3, `Get(1)`=2, `Get(2)`=3,
  and `Put(2, 9)` **writes back to the original array**;
- `Wrap(byte[]{7,8,9})`: capacity 3, position 0, limit 3, `Get(2)`=9.

`bug_hunting/libcoreargs` has **zero FAULT** on the new entries (`Allocate(INT_MAX)` and `AllocateDirect(INT_MAX)` can both answer at once:
one byte element, two gigabytes at a time, within the range that can be carried).

### 6.136 The factory of `CharBuffer` gained the metadata side (`CCharBufferFactory`, 2026-10-31)

The two static factories of `java.nio.CharBuffer` (`allocate` and the four `wrap`s) exist on C++ (the `CharBufferFactory` facade),
but **there is not one line of cdl** — a caller that has only metadata cannot make a `CharBuffer`, and so cannot drive a decoder/encoder step by step.
`testTypedBuffers` 21 → **22 cases**.

**What this batch added** (the two-part form of `File.h`; the previous batch, written the way `CSystem` is, collided with `Object`/the generated header, and was withdrawn and redone):

1. `libcore/cdl/como/io/ICharBufferFactory.cdl`: five methods (`Allocate`, `Wrap`×4),
   and `coclass CCharBufferFactory` added in `io.cdl`;
2. `CharBufferFactory` (a hand-written class) changed to `public Object, public ICharBufferFactory`, five instance methods added,
   and `COMO_INTERFACE_IMPL_1(CharBufferFactory, Object, ICharBufferFactory)` in `CharBufferFactory.cpp`;
3. `libcore/inc/como/io/CCharBufferFactory.h`: `#include "como/io/CharBufferFactory.h"`
   + `#include "_como_io_CCharBufferFactory.h"` + `Coclass(CCharBufferFactory), public CharBufferFactory { COMO_OBJECT_DECL(); };`
   (the same shape as `CFile.h`); `COMO_OBJECT_IMPL(CCharBufferFactory);` in `io.cpp`;
4. `_como_io_CCharBufferFactory.cpp` added to the **generated-source list** of `libcore/src/CMakeLists.txt`
   (this list is written item by item; without the addition, `GetCCharBufferFactoryClassObject` cannot be linked).

**Three places fixed along the way (all caught by `bug_hunting/libcoreargs` the moment the new entry was exposed)**:

- `CharBuffer::Wrap(Array<Char>, …)`, given a **null array**, walked all the way to `buf.GetLength()` — **a segmentation fault**; changed to answer
  `E_NULL_POINTER_EXCEPTION` (Java is also NPE);
- both overloads of `CharBuffer::Wrap(ICharSequence*, …)`, given a **null text**, likewise segfault; likewise changed to NPE;
- `CharBuffer::Allocate(Integer.MAX_VALUE)` handed over an 8 GB buffer, and the process then could not hold it (the fuzz case "does not answer");
  changed so that **an allocation over 2 GB−1 bytes at once answers `E_OUT_OF_MEMORY_ERROR`** (Java throws `OutOfMemoryError` for the same request).

**Criterion**: `WhatTheMetadataMakesOfACharBuffer` — make buffers from `CCharBufferFactory`: the capacity/position/limit of `Allocate(4)` is
`4/0/4`; `Wrap("abc")` spans three positions and reads `a`/`c`; `Wrap("abc",1,3)` still has capacity 3, position 1, limit 3 (Java's window semantics,
and an absolute read can still read the 0th); `Wrap(char[]{x,y,z},1,2)` has capacity 3, position 1, limit 3, and `Put(2,'Z')` **writes back to the original array**.
After the three fixes, `test/bug_hunting/libcoreargs` went from red to green.

**The byte-buffer copy (`CByteBufferFactory`) is left to the next batch**: the structure is exactly the same. All that is missing is `IByteBufferFactory.cdl`
+ one `CByteBufferFactory.h` + one line of the generated-source list.

### 6.135 `formatToCharacterIterator` could never answer: two infinite loops and one range compared backwards (B173, 2026-10-31)

When the previous batch wrote out the criterion of `formatToCharacterIterator`, the case **hung** (the `timeout` came due). Tracing back from where it hung,
two real defects were caught on the road this API must take — both are in **the copy constructor of `AttributedString`**, and both are in the span **that copies from an iterator**.

**B173, the first place: the loop that reads text never advances.**

```cpp
    textAlias->SetIndex(beginIndex);
    Integer textIndex;
    while (textAlias->GetIndex(textIndex), textIndex < endIndex) {
        Char c;
        textAlias->Current(c);       // reads one character, but does not move the position
        textBuffer->Append(c);
    }
```

`Current` does not move the position, and the loop body never `SetIndex`s either — so **the same character is read for a lifetime**. Empty text does not walk this loop,
so the existing cases (which use the test stand-in `TestAttributedCharacterIterator`) had been green all along; really copying from an iterator that has content
never returns. Changed so that every round `SetIndex`s to the next position.

**B173, the second place: the range comparison was backwards, and every mark was dropped.**

```cpp
                    if (limit < beginIndex) {      // should be >
                        if (start < beginIndex) start = beginIndex;
                        if (limit < endIndex) limit = endIndex;   // should be >
```

When taking "the runs that fall into this range", both comparisons were written backwards, and the result is that **a run covering the whole span is neither taken nor clipped**, and not one mark can be copied over.
Changed to `limit > beginIndex` and `limit > endIndex`.

**This batch also filled in the multi-value side along the way**: `IMessageFormat` gained an overload `FormatToCharacterIterator(Array<IInterface*> arguments, …)`
(what the Java side takes is an `Object[]`), packed internally into an `IArrayHolder` and then walking the original road — the "multiple values cannot be reached" that the previous batch recorded
is therefore closed.

**Criterion** (`testMessageFormat` 34 → **35 cases**, `testAttributedString` 13 → **14 cases**):

- `WhatIsWrittenIsMarkedUpPartByPart`: `{0} {1}` writes (1234, "x"), and the **count** of marks is compared character by character against JDK 17 —
  the seven places of `1,234 x` are `2, 3, 2, 2, 2, 0, 1` (the grouping-separator place has one more than a digit); before the change **it hung and did not return**, and after the first place was fixed
  these seven places were `1, 1, 1, 1, 1, 0, 1` (the digits' own marks were all lost), and only after the second place was fixed did it agree with Java;
- `WhatAWorkingOfNumbersMarksUp`: the `IFormat` surface writes 1234.5, and every place of `1,234.5` has at least one mark;
- `AValueThatIsNotAnArrayIsRefused`: a single value (not an array) is refused (Java throws CCE, this library answers NPE);
- `ACopyIsMadeWhateverPlaceTheIteratorStandsAt` (`testAttributedString`): copy the text from an iterator that "has already walked to the end",
  and the answer has to be the whole span (0..3) with the marks coming along — before the change **it hung**.


**One more added: a copy of a clipped span.** `ACopyOfAPartKeepsTheRunsThatReachIntoIt` (`testAttributedString` 14 → **15 cases**):
on `abcdef`, the span `cd` carries a mark, copied from 1 to 5, and the answer has to be `bcde` (0..4) with the mark landing at 1..3 inside the copy — this one really walked the two clipping branches
`start < beginIndex` / `limit > endIndex` that were fixed (before the change this one would also hang, because it is the same constructor).
Along the way, the loop that "walks forward by run" was filled in as a writing that **certainly advances** (`SetIndex(limit > textIndex ? limit : textIndex + 1)`):
a run that cannot answer a farther position is only stepped over, and does not let the same position be asked for a lifetime.
### 6.134 `formatToCharacterIterator`: the first criterion, and two places that cannot be reached (2026-10-31)

Source: `test_formatToCharacterIteratorLjava_lang_Object` of
`harmony-tests/.../java/text/MessageFormatTest.java`. **The whole library had not one case of it before** (`grep` came back zero).
`testMessageFormat` 32 → **34 cases**.

**What was asked and pinned**:

- `IFormat::FormatToCharacterIterator(value, …)` for a number (the number shape of `NumberFormatFactory` writes 1234.5)
  answers the text `1,234.5`, and **every character carries at least one mark** (Java is the same: each digit of a number, and each separator, is one
  `NumberFormat.Field`);
- `IMessageFormat::FormatToCharacterIterator`, given **a single value** (not an array), **refuses**: Java casts it to
  `Object[]` and throws `ClassCastException`, and this library answers `E_NULL_POINTER_EXCEPTION` (the implementation `IArrayHolder::Probe`s first).
  Both roads refuse. Only the error code differs. The case asserts only "refused", and does not lock which code into the assertion.

**Two places that cannot be reached, recorded as they are**:

1. **The "which argument index" mark of `MessageFormat` cannot be asked**. In Java, every character written by `{0} {1}`, besides
   `NumberFormat.Field`, also carries a `MessageFormat$Field(message argument field)=0`; this library's
   `IMessageFormatField` **is an empty interface** (`interface IMessageFormatField {}` in cdl), and has no value that can be taken,
   so "which character belongs to which argument index" has no criterion now.
2. **Giving several values at once cannot be reached either**. `FormatToCharacterIterator` wants an `IArrayHolder`, and the `CArrayHolder::New` the test can get
   is a **client stub**, whose parameter is a `Triple` (the on-the-wire shape), not `Array<IInterface*>`;
   either add `CArrayHolder.h`/`ArrayHolder.h` to the deploy list, or add a cdl overload of
   `Array<IInterface*>` to `FormatToCharacterIterator` — the former would pull in generated headers, the latter is an interface change, and both are left to a batch of their own.

**One small thing in the implementation, noted**: `MessageFormat::FormatToCharacterIterator`, for an argument that "is not an array", first logs
`Logger::E("MessageFormat", "formatToCharacterIterator must be passed non-null object")` and then answers NPE —
this is the caller's mistake, and it has already been answered by the return value. By the project's rule it should not be logged as ERROR (this batch did not touch it; it stays on the B list).

### 6.133 Where a run of `AttributedString` breaks (2026-10-31)

Source: `test_addAttributeLjava_text_AttributedCharacterIterator$AttributeLjava_lang_ObjectII` and
`test_addAttribute(...Ljava_lang_Object)` of `harmony-tests/.../java/text/AttributedStringTest.java` (the other three had already been migrated). `testAttributedString` 12 → **13 cases**.

**This batch corrected a guess that had been taken for granted.** I had thought "adjacent and the same value ought to be merged into one run", so I asserted that
after `addAttributes(the same key, the same value, 1, 3)`, `getRunStart()` ought to be 0 — the case went red,
and I went back and asked JDK 17:

```
first: addAttribute(X, "en", 0, 4)        → runStart=0 runLimit=4
again: addAttributes({X:"en"}, 1, 3)      → runStart=0 runLimit=1     ← Java breaks here too
change: addAttributes({X:"fr"}, 1, 3)      → at 1, runStart=1 limit=3
```

**Java's run breaks at "the place where the value was put down", not at "the place where the value changed"** — putting the same value down again breaks it all the same, and only the value read at each position
is unchanged. The case was changed to three things, following Java: after putting the same value down again, the two spans `[0,1)` and `[1,4)`; the reading at each place is unchanged (all `en`);
after changing the value, 1..3 is `fr` and the two ends are still `en`, and `getRunStart/getRunLimit` line up span by span.

**Result: consistent with Java, and no defect was caught.** This is written down because it is easy to be led off by "obviously it ought to merge" — the next time a run's criterion is written, ask
JDK's shape first, and do not go by intuition.

### 6.132 The eighteen marks of `DateFormat.Field` filled into the interface, and the refusal of `OfCalendarField` (B171 closed, B172, 2026-10-31)

B171 recorded by the previous batch (the marks cannot be reached) is closed by this batch, and along the way one that **should have refused and did not** was caught (B172).
`testSimpleDateFormat` 28 → **29 cases**.

**What was added**: that `Class` interface in `SimpleDateFormatClass.cdl` gained nineteen more methods — `OfCalendarField(Integer, …)`
and eighteen constants (`GetERA`/`GetYEAR`/…/`GetTIME_ZONE`, each answering an `IDateFormatField`). **A new
`DateFormatStatic::Class` was not opened**: two `Class` names on one class cannot be told apart (the `ChoiceFormat` batch had already stepped on this), so
the statics of `DateFormat` and the statics of `SimpleDateFormat` sit in the same `Class`, served by `CSimpleDateFormat`.

**B172 (fixed): `OfCalendarField` answered an empty mark.** The mapping table is opened by `ICalendar::FIELD_COUNT`, and only "the cells that have a mark"
are filled; `OfCalendarField(ZONE_OFFSET)` lands on an empty cell, and this library **answered NOERROR + an empty mark**, while Java throws
`IllegalArgumentException` ("Unknown Calendar constant 15"). Changed so that an empty cell also refuses (`calendarField` out of bounds, or that cell empty,
both answer `E_ILLEGAL_ARGUMENT_EXCEPTION`), and that line of `Logger::E` was removed (the caller's mistake is answered by the return value, and should not be logged as ERROR).

**Criterion** (`WhatEachMarkOfADateStandsFor`, twenty-nine assertions):

- the eighteen marks compared one by one against JDK 17's `getCalendarField()`: `HOUR_OF_DAY1`/`HOUR1`/`TIME_ZONE` answer **-1**, and the rest answer their own
  calendar field;
- the mark of `OfCalendarField(HOUR_OF_DAY)` has `GetCalendarField` also `HOUR_OF_DAY` (that is, the one counted from zero);
- both `OfCalendarField(-1)` and `OfCalendarField(ZONE_OFFSET)` **are refused** (before the change, `-1` was already refused, and `ZONE_OFFSET` answered an empty mark);
- a `FieldPosition` made by a **mark** walks `MMMM d, yyyy` once: `begin/end` is 0..7, `GetFieldAttribute` is **non-empty**,
  and its `GetCalendarField` is `MONTH` — this is the half the previous batch could only record.

### 6.131 "Which part this span of text is": `FieldPosition` and `DateFormat.Field` (B171, 2026-10-31)

Source: the `format(Date, StringBuffer, FieldPosition)` family in `luni/src/test/java/libcore/java/text/DateFormatTest.java`.
`testSimpleDateFormat` 27 → **28 cases** (`testDateFormatField` is still 2 cases; see below).

**What was asked**: write 2020-01-15T10:30Z in UTC with `MMMM d, yyyy`, hand it a
`FieldPosition(ICalendar::MONTH)` made by a **calendar-field number**, and all three things that come back are right (consistent with JDK 17):

- the text is `January 15, 2020`;
- the month span is 0..7, and the year span is **12..16** (the four characters after `15, `);
- **`GetFieldAttribute()` answers empty** — the first version of the case had this wrong: Java also answers
  null for "a `FieldPosition` made by a number" (only one made by `DateFormat.Field` answers a mark), and `GetField()` is that number. The case has been changed to follow Java.

**B171 (recorded, not changed): the constants of `DateFormat.Field` and `OfCalendarField` cannot reach metadata.**
`DateFormat::Field` has `OfCalendarField(int)` and eighteen constants (`ERA`/`YEAR`/`MONTH`/…) on C++,
but `IDateFormatField.cdl` declares only `GetCalendarField`, and there is not one line of cdl for the constants or `OfCalendarField` —
so a caller that has only metadata cannot make "a `FieldPosition` made by a mark", and so cannot ask the other half of the semantics
(`FieldPosition(DateFormat.Field.MONTH)` comes back carrying a mark, and `begin/end` is likewise correct).
Filling it in has to touch cdl (the kind `DateFormatClass.cdl` is), and add `DateFormat.h` and the headers it depends on to the deploy list
(it pulls in a string such as `AttributedCharacterIteratorAttribute.h`). That is the size of a batch of its own; this batch only records it.
**Two more comparisons** (JDK 17, used to record the shape): `getCalendarField()` of `DateFormat.Field.HOUR_OF_DAY1`/`HOUR1`
is **-1** for both (only the two counted from zero answer `HOUR_OF_DAY`/`HOUR`), `TIME_ZONE` is also **-1**,
and `ofCalendarField(-1)` throws `IllegalArgumentException`.

### 6.130 "What each argument index of `MessageFormat` is written with" (2026-10-31)

Source: the four families `test_getFormats`,
`test_getFormatsByArgumentIndex`, `test_setFormatByArgumentIndex`, and `test_setFormats$` of `harmony-tests/.../java/text/MessageFormatTest.java` (not one of them had been migrated before).
`testMessageFormat` 31 → **32 cases**.

**Six things asked** (every answer taken from JDK 17, `Locale.US`):

1. the **length of `GetFormats()` is the number of argument indexes in the pattern**, and an index that was never given is empty (`null`);
2. after `SetFormatByArgumentIndex(1, percent)`, `GetFormats()[1]` is non-empty, and the length is unchanged;
   formatting `1 / 0.5 / 3` with the same pattern gets `1 50% 3`;
3. `SetFormatByArgumentIndex(9, …)` past the pattern's indexes **is not refused** (Java accepts it and forgets it, and does not throw);
4. `SetFormats` given two at once: length 2, the first non-empty, the second empty;
5. **giving empty and "not giving" are not the same thing**: the index that was given empty is still written as it was (`"x"`), and the one given a percent writes `25%` — together `25% x`;
6. after the whole span is given with `SetFormats`, the result of `Format` agrees with the result of giving it index by index.

**Result: all consistent with Java, and no defect was caught.** The blank of this family before was "the test had not been done", not a problem in the implementation.

### 6.129 The factories of `DateFormat` filled into the interface (the counterpart that goes through `CDecimalFormat`, 2026-10-31)

Source: the family `getInstance`/`getDateInstance`/`getTimeInstance`/`getDateTimeInstance`/`getAvailableLocales` in
`luni/src/test/java/libcore/java/text/DateFormatTest.java` and the harmony counterparts.
`testSimpleDateFormat` 26 → **27 cases**.

**Why it hangs on `CSimpleDateFormat` rather than on `IDateFormat`**: `IDateFormat` is served by **four** coclasses,
and writing it with `@Involve` would make all four implement it once; `ISimpleDateFormat` corresponds only to `CSimpleDateFormat` (Java's
`getDateInstance` already answers a `SimpleDateFormat`). This is the same tradeoff as the `NumberFormat` batch (hung on `CDecimalFormat`),
and the reason is written into the cdl comment.

**What was added**: `libcore/cdl/como/text/SimpleDateFormatClass.cdl` → `SimpleDateFormatStatic::Class`,
ten methods (`GetInstance`, three overloads each of `GetDateInstance`/`GetTimeInstance`/`GetDateTimeInstance`,
`GetAvailableLocales`), implemented on `SimpleDateFormat`, each forwarding to the static of the same name on `DateFormat`.

**Two places that differ from the `NumberFormat` batch**:

- **No rename**: the statics of `DateFormat` keep their original names, and the instance methods of the same name on `SimpleDateFormat` **hide** them
  (C++ name hiding is legal), and the implementation explicitly writes `DateFormat::GetDateInstance(...)` to call the base's copy. That way
  other callers inside the library (`MessageFormat`, `Formatter`) do not have to change one line.
- **The macro still wants a simple name**: the same as `DecimalFormat.cpp`, `typedef SimpleDateFormatStatic::Class
  SimpleDateFormatStaticClass;` plus an `IID_` alias of the same name, avoiding the name clash with `como::core::Class`.

**Criterion**: `testSimpleDateFormat` 26 → **27 cases** (`WhatTheShapesOfADateAreThroughTheMetadata`: from a
`SimpleDateFormat` instance, `Probe` to `SimpleDateFormatStatic::Class`, and through it take `GetDateInstance(SHORT, en-US)`,
format 2020-01-15T10:30Z to get `1/15/20`, then ask the default shape and the available-locale table).

### 6.128 The thirteen months of `DateFormatSymbols`, and "what is given is what is received" (B170, 2026-10-31)

Source: the family `getMonths`/`getWeekdays`/`getAmPmStrings`/`getEras`/`setZoneStrings` in
`luni/src/test/java/libcore/java/text/DateFormatSymbolsTest.java` and the harmony counterpart. `testDateFormatSymbols` 6 → **8 cases**.

**The two lines this batch added**:

1. `TheShapeOfTheWordsAndWhatMayBeStatedInTheirPlace`: Java's shape is pinned — **13** months (the thirteenth is an empty character,
   for a calendar that has a leap month), 13 short month names, **8** weekdays and the 0th is an empty character (weekdays are lined up starting at position 1), 8 short weekdays,
   **2** am/pm, and 2 eras.
2. `TheNamesOfTheTimesOfTheWorldMayBeStated`: after `setZoneStrings` is given one row (`GMT+05:00` / `Five` / `Five` /
   `Fv` / `Fv`), `getZoneStrings` answers that row back as it was.

**B170: there were only twelve months.** This library's `mMonths`/`mShortMonths` take ICU/`LocaleData`'s twelve month names directly, so `GetMonths`
answers **12**; Java answers **13** (the thirteenth is an empty character). The change: after `Initialize` has taken the month names, add one empty place (
`WithPlaces(13, ...)`), and only on the **initial-data** side — the two setters keep "what is given is what is received".

**One detour, recorded as it is**: the first version added "refuse if the length is wrong" to the six setters (13/13/8/8/2/2), and the existing cases all went red
(they are exactly the ones that try 2, 3, and 1). So I went back and asked the JDK: after `setMonths(new String[]{ "a", "b" })`,
`getMonths().length` is **2**, and after `setEras(new String[]{"e"})` it is **1** — Java's setters **do not pad**,
and only the **initial data** is a fixed length. So the guards and the padding of those six setters were all withdrawn, and only the one place in initialization was kept.

### 6.127 The letters of a place and of the week-year in `SimpleDateFormat`, and `ZZZZZ` (B169, 2026-10-31)

Source: the `Z`/`X`/`z`/`Y` family in `luni/src/test/java/libcore/java/text/SimpleDateFormatTest.java`;
`testSimpleDateFormat` 24 → **26 cases**.

The existing `EveryLetterWritesThePartItStandsFor` listed 28 letters, and **the only ones missing were the letters of a place** (`z`/`Z`/`X`),
and also the week-year (`Y`) and the localized pattern (`applyLocalizedPattern`). This batch adds two:

- `WhatTheLettersOfAPlaceWrite`: at the moment 2020-01-15 10:30 UTC, `z` → `UTC`, `zzzz` → `UTC`, `Z` → `+0000`,
  `ZZ` → `+0000`, `X`/`XX`/`XXX` → `Z`, `Y` → `2020`, compared one by one against JDK 17.
  **`zzzz` answering `UTC` is not a defect**: the time zone in the case is a hand-made `SimpleTimeZone`, and it has no name of its own. Java's
  `SimpleTimeZone` likewise answers `UTC` (Java outputting `Coordinated Universal Time` is because what I used was `ZoneInfo`);
  the first version of the case took `ZoneInfo`'s answer as the expectation, and was corrected by this line.
- `WhatALocalizedPatternIsReadAs`: after `applyLocalizedPattern("dd/MM/yyyy")`, `toPattern` answers the same pattern,
  and formatting that moment gets `15/01/2020`.

**B169 (recorded, not fixed): `ZZZZZ` was written as `GMT+00:00`.** Java answers `+0000` for `ZZZZZ` (this version of Android's
`SimpleDateFormat` treats five `Z`s and one `Z` as the same thing), and this library answers `GMT+00:00` — that is, it fell onto the localized GMT
format. The letters `Q`/`e`/`g`/`v`, which Java got only in Java 7, are refused on both sides (`IllegalArgumentException`), so they were not asked.

### 6.126 The eight rounding rules of `DecimalFormat`, and a "tie that is not a tie" (B168, 2026-10-31)

Source: the family `setRoundingMode`/`getRoundingMode`, `setDecimalSeparatorAlwaysShown`, `setGroupingSize`, and `toPattern` in
`luni/src/test/java/libcore/java/text/DecimalFormatTest.java` and harmony's `DecimalFormatTest`.
`testDecimalFormat` 13 → **16 cases**.

**Three lines added**:

1. `HowTheLastDigitKeptIsSettled`: the eight rules of `java.math.RoundingMode` × four numbers that **a double can represent exactly**
   (2.25, -2.25, 2.75, -2.75), cell by cell against JDK 17; `UNNECESSARY` ought to be refused on all four numbers (Java is
   `ArithmeticException`), while a number such as `2.4` that lands exactly in the pattern is written as usual under all eight rules.
2. `WhatTheWholeNumberShapeSettlesToOnItsOwn`: the default rule of `#,##0` is **ties round to even** (2.5→2, 3.5→4, -2.5→-2),
   and after changing it to `HALF_UP` it becomes 2.5→3, -2.5→-3.
3. `TheMarksOfTheShapeThatThePatternDoesNotHold`: `setDecimalSeparatorAlwaysShown` (2 → `"2."`),
   `setGroupingSize(3)` and a seven-digit number (`1,234,567`), and `toPattern` read back.

**The enumeration name cannot be used, so a number stands in**: `como::math::RoundingMode` has only a forward declaration in the test's TU (the interface header carries it as an opaque type),
so the rules are written with Java `BigDecimal`'s numbers (UP 0, DOWN 1, CEILING 2, FLOOR 3, HALF_UP 4, HALF_DOWN 5, HALF_EVEN 6,
UNNECESSARY 7) and then cast, and the case comment says which rule this is.

**B168 (recorded, not fixed): a tie that is not a tie.** 2.35 in a double is 2.3499999999999996, and is **not** a tie. Java takes its
shortest decimal representation ("2.35") and treats it as a tie, so both `HALF_DOWN` and `HALF_EVEN` answer `2.4`; this library treats it by the double's **exact value**,
and answers `2.3` (`HALF_UP` also answers 2.3, and Java answers 2.4). This is not the case written wrong. It is that the step "turn a double into decimal digits" differs on the two sides:
Java uses the shortest representation, and this library uses the exact value. Unifying them would mean changing the double→digits span on the formatting path (which pulls in `Formatter`'s `%f` and
`String::Format`). The risk is not small, and this library's answer is closer to the original value mathematically — so it is recorded as a **known difference**. The case uses only the four numbers that can be represented exactly,
so the difference is not locked into the assertion.

### 6.125 The four factories of `java.text.NumberFormat` filled into the interface (2026-10-31)

Source: the family `getInstance`/`getNumberInstance`/`getIntegerInstance`/`getCurrencyInstance`/`getPercentInstance` in
`luni/src/test/java/libcore/java/text/NumberFormatTest.java` and harmony's `NumberFormatTest`.
`testNumberFormat` 4 → **5 cases**.

**Why it could not be reached before**: these four factories are C++ statics (the library has the facade `NumberFormatFactory`, and a C++ caller can get it),
but **there is not one cdl declaration**, so a caller that goes through metadata cannot get "Java's four shapes" — the same kind as the `System`/`Thread` batches.

**What this batch added**: `libcore/cdl/como/text/NumberFormatClass.cdl` → `NumberFormatStatic::Class`, eleven methods
(two overloads each of `GetInstance`/`GetNumberInstance`/`GetIntegerInstance`/`GetCurrencyInstance`/`GetPercentInstance`,
plus `GetAvailableLocales`), served by `CDecimalFormat`, and the eleven methods forward to `NumberFormatFactory`.

**Two pits stepped on, written down**:

1. **It cannot be put on the `NumberFormat` base class**. The first version was written that way, and `ChoiceFormat.cpp` immediately reported
   `reference to 'Class' is ambiguous` — `ChoiceFormat` itself already has `using como::text::ChoiceFormatStatic::Class`,
   and `como/core/Class.h` has another `class Class` (the coclass of java.lang.Class); after `Class` was added to the base class,
   the subclass's TU had three types of the same name that could not be told apart.
2. **It also cannot be on `CChoiceFormat` at the same time**: `@Involve` was first written as `INumberFormat`, which would require both coclasses to serve it;
   changed to `IDecimalFormat`, hung only on `CDecimalFormat`. The reason is written into the cdl comment: two `Class` names on the same class cannot be told apart.
3. **What the macro wants is a simple name**: `COMO_INTERFACE_IMPL_2` uses `Interface2` both as the type and to spell `IID_##Interface2`, so
   `DecimalFormat.cpp` first writes `typedef NumberFormatStatic::Class NumberFormatStaticClass;` and an
   `IID_NumberFormatStaticClass` of the same name, and the macro uses the alias — that way it neither clashes with `como::core::Class` nor requires the macro to be changed.

**One rename along the way**: the public statics `GetInstance`/`GetNumberInstance`/… of `NumberFormat` were changed to `NewInstance`/`NewNumberInstance`/…,
so they do not conflict with the interface methods (the same name and the same parameters); the private `GetInstance(locale, choice, out)` is the real factory, and the name is kept.
The callers (`NumberFormatFactory`, `SimpleDateFormat`, `MessageFormat`, `Formatter`, and `testMessageFormat`) were changed along with it.

**Criterion**: `testNumberFormat` 4 → **5 cases** (`WhatTheMetadataAnswersAboutTheFourShapes`: from a `CDecimalFormat`
instance, `Probe` to `NumberFormatStatic::Class`, and through it build the four shapes number/integer/currency/percent and ask each once
(`1,234.5`, `1,234` (HALF_EVEN), `$1,234.50`, `50%`), then ask the available-locale table and the default shape); the answers are the same, line by line, as the case of the C++ facade.
The aubsan tree: `testNumberFormat` 5/5, `testMessageFormat` 31/31, zero sanitizer reports.

### 6.124 Nine questions of `java.lang.Character`, and two new methods (B167, 2026-10-31)

Source: the classification family in `harmony-tests/.../java/lang/CharacterTest.java` (76 methods): `test_getType`, `test_isDefined`,
`test_isMirrored`, `test_isIdentifierIgnorable`, `test_isJavaIdentifierStart`, `test_isJavaIdentifierPart`,
`test_isUnicodeIdentifierStart`, `test_isUnicodeIdentifierPart`, `test_isSpaceChar`. `testCharacter` 18 → **19 cases**.

**The method**: take 39 code points, covering control characters, three separators, marks, digits of other letters, the number class (`Nl`: Roman numeral U+2160, ideographic number U+3007,
superscript U+00B2), titlecase digraphs (U+01C4/01C5/01C6), combining marks, surrogate U+D800, the private-use area, `U+FFFD`, the noncharacters `U+FFFF`
and `U+10FFFF`, and the supplementary-plane U+1D7D8 and U+1F600; the answer of every row was generated directly by the local JDK 17 (`/tmp/como-probe/CH2.java` printed in the shape of a
C++ table), **not copied from output, and not computed by hand**. The result of comparing the nine questions row by row: **apart from the two methods below, all agree**.

**B167: two methods were entirely absent.** `isJavaIdentifierStart`/`isJavaIdentifierPart` do not exist in any of the three places, the C++ header, the cdl, and the coclass —
so "can this name be an identifier" cannot be asked. While filling them in, one more pit was found: ICU's `u_isJavaIDStart` **excludes Nl**
(Java's `isLetter` counts `Nl` as a letter). Copying ICU would make the Roman numeral U+2160 and the ideographic number U+3007 answer "cannot start". So the two methods
were **written by hand by Java's rules** (Start = letter including Nl | connector punctuation | currency symbol; Part = the former | number | combining mark and nonspacing mark | ignorable character),
and do not go through those two ICU functions.

**Criterion and two rounds of before-change comparison**: `testCharacter` 18 → **19 cases**; the version that copied ICU was red on U+2160/U+3007; filling in only Nl and forgetting the currency symbol made
`U+00A2`/`U+20AC` red — both rounds were actually run.

**Another thing in the same batch**: `testFile` 17 → **18 cases** (`WhatAPlaceSaysOfItselfWithoutTheDisk`: seven path shapes × `toString`/
`getPath`/`hashCode`/`isAbsolute`/`getAbsolutePath`, `hashCode` compared value by value as Java's `path.hashCode() ^ 1234321`),
**and no defect was caught**.

### 6.123 The static members of `java.lang.System`: properties, the environment, and the security manager (2026-10-31)

Source: `harmony-tests/.../java/lang/SystemTest.java` (`test_getProperty`, `test_getPropertyLjava_lang_StringLjava_lang_String`,
`testEnvUnmodifiable`, `test_getSecurityManager`, and so on). `testSystem` 4 → **7 cases**. Ground truth is taken from the local JDK 17 (`/tmp/como-probe/SYS.java`).

**Why it could not be reached before**: `ISystem` has only two clocks (`GetCurrentTimeMillis`/`GetNanoTime`), while the C++ `System`
has long had `GetProperty` (two overloads), `GetEnv`, `GetLineSeparator`, `GetOut`, `GetErr`, `GetSecurityManager` —
not one `.cdl` declaration, so callers outside the library, and the tests, could not reach them (the same kind of gap as those five statics of `Thread`).
The comment of `ISystem.cdl` actually says "the rest of System (streams, properties, arraycopy, environment) lives in
its own contracts", and those contracts had just never been written.

**What this batch added**: `libcore/cdl/como/core/SystemClass.cdl` (new) → `SystemStatic::Class`, four members:
`GetProperty` (two overloads), `GetEnv`, `GetLineSeparator`, `GetSecurityManager`; `CSystem` gained
`public SystemStatic::Class` and uses `COMO_INTERFACE_IMPL_2(CSystem, Object, ISystem, Class)`, and the four methods forward to
the statics of the same name on `System`.

**`GetOut`/`GetErr` did not come in, and the reason is recorded**: `IPrintStream` is in the `como::io` module, and `core.cdl` is parsed before `io.cdl`,
so only a file-level forward declaration `interface como::io::IPrintStream;` can be used; but `[out] IPrintStream&& out` (an `&&` out parameter) requires the
type **to be fully declared**, and a forward declaration is enough only for `[in] IPrintStream*` (`IStackTrace.cdl` uses it that way). Neither road works,
so these two methods are left to the batch that "puts the io surface of System in a file of its own"; `System.out`/`err` can still be taken from C++ for now,
and the `PrintStream` family of cases also covers their behavior.

**Two log places fixed along the way**: `System::CheckKey` used to log `Logger::E` for an empty key, and `System::GetEnv` also logged for an empty name —
both are expected boundary conditions, and by the project's rule they should not be output as ERROR.

**One semantic correction of `CheckKey`**: it used to be "both empty and a null pointer answer `E_ILLEGAL_ARGUMENT_EXCEPTION`", while Java separates them clearly:
`getProperty(null)` is `NullPointerException`, and `getProperty("")` is `IllegalArgumentException`. Changed to two questions, two answers.

**Criterion** (three, all in `testSystem`):

- `WhatThePropertiesOfTheSystemSay`: `lineSeparator()` is `"\n"` and equals `getProperty("line.separator")`;
  `file.separator` is `/`, `path.separator` is `:`; a property that does not exist answers null; the overload with a default value answers the default value;
  `getProperty(null)` and `getProperty(null, def)` answer `E_NULL_POINTER_EXCEPTION` (`0x80010102`),
  and an empty key answers `E_ILLEGAL_ARGUMENT_EXCEPTION`.
- `WhatTheEnvironmentOfTheSystemSays`: `getenv("PATH")` equals the process's `getenv("PATH")`; a name that does not exist answers null;
  `getenv(null)` answers NPE.
- `ASecurityManagerIsNotThereUnlessOneIsSet`: `getSecurityManager()` answers null and `NOERROR` (Java is also null).

**One difference recorded as it is**: this runtime's property table has only three separators, `como.class.path`, `como.io.tmpdir`, and `user.home`
(`HardcodedSystemProperties` and `SetDefaultChangeableProperties`), and **does not have** the names Java always has, such as `java.version`, `os.name`,
and `user.dir` — the case does not write them as "ought to exist". It pins "`java.version` answers null" and
writes it here: filling them in would mean really giving a version and platform information, and it cannot be invented.

**A pit stepped on while writing the case (written down)**: the first version of `TheSystemClass()` built a local `AutoPtr<ISystem>` inside the function and then returned
the raw pointer of `SystemStatic::Class::Probe(...)` — the object was released when the function returned, and aubsan immediately reported
`heap-use-after-free` (in **the case**, not in the library). Changed to hold it with a function-level `static AutoPtr`.

### 6.122 The 130 seconds of `ToLowerCase`: one character makes one String (B166 closed, 2026-10-31)

Source: three `did not answer at all` in the full suite of the aubsan tree, in `test/bug_hunting/libcoreargs` —
`IClass::ForName`, `IClass::GetPrimitiveClass`, `ILocaleBuilder::SetLanguageTag`, and the input of each is a text of 720000 characters.

**The root cause is not in those three methods.** `String::ToLowerCase`/`ToUpperCase` accumulate the result character by character with `AppendOneChar`,
and `AppendOneChar` does `String::FromBytes` each time (newly allocating a 1-character String) and then `+=`; in release this is only a constant factor
(720000 characters, 27 ms), and the same path in aubsan takes **130484 ms** — so those three methods look as if they "do not answer".
`Class::FindPrimitiveKind` also does one `ToLowerCase()` of **the whole name**, and `ForName`/`GetPrimitiveClass` inherit that cost.

**The change**: the two conversion functions were changed to "accumulate in one buffer and then build one `String`" (`std::vector<Char>` + `String(Array<Char>)`),
special case mappings (the kind `ß` → `ss`) append into the same buffer, the judgment of `changed` and the semantics of "if nothing changed, return itself" are unchanged, and `AppendOneChar` was deleted.
`FindPrimitiveKind` also gained a length short circuit: the longest built-in type name is `boolean`, seven characters, and a name longer than eight cannot be one of them,
so there is no need to make a lowercase copy first.

**Criterion (before the change → after the change, aubsan tree)**:

| Call (720000 characters) | Before | After |
|---|---|---|
| `String::ToLowerCase` | 130484 ms | **58 ms** |
| `IClass::ForName` | 130484 ms | **76 ms** |
| `IClass::GetPrimitiveClass` | 127647 ms | **0 ms** |
| `ILocaleBuilder::SetLanguageTag` | (dragged along) | 102 ms |

`test/bug_hunting/libcoreargs` under the aubsan tree **went from red to green** (1 test passed, no FAULT line).

**The semantics were not moved**: `WhatJavaAnswersOfEachCaseThatIsNotOneCharToOneChar` of `testCString` (the special-case table),
`WhatJavaAnswersOfASigmaAtTheEndOfAWord` (final sigma), and the family of text containing NUL are all green as before; also added
`ATextOfAHundredThousandCharactersIsMadeLowerAndUpperWhole` (100000 characters: a character that does not change is not changed, and both ends and every place are right),
`testCString` 20 → **21 cases**.

**The lesson this one leaves**: a character-by-character `+=` of `String` is cheap enough in release that it cannot be seen, and only the sanitizer's constant factor magnifies it into "does not answer";
when writing a core string operation, write it as "accumulate in one buffer and then build once", and do not make a String on every append.

### 6.121 Five static members of `Thread`: the interface filled in, and a failure has someone to receive it (2026-10-31)

Source: `test_holdsLock`, `test_activeCount`,
`test_enumerate`, `test_dumpStack`, `test_setUncaughtExceptionHandler`,
`test_getUncaughtExceptionHandler`, `test_setDefaultUncaughtExceptionHandler`,
`test_getDefaultUncaughtExceptionHandler` of `harmony-tests/.../java/lang/ThreadTest.java`. `testThreadCli` 15 → **20 cases**.

**Why it could not be reached before**: the four `HoldsLock`/`ActiveCount`/`Enumerate`/`DumpStack` **have long existed** on the C++ `Thread`,
but there is not one `.cdl` declaration — callers outside the library (and the tests) could not reach them, and they had never been asked.
`UncaughtExceptionHandler` did not exist at all.

**What this batch added**:

- `libcore/cdl/como/core/ThreadClass.cdl` (new): `ThreadStatic::Class`, six members —
  `HoldsLock`, `Enumerate`, `ActiveCount`, `DumpStack`, `SetDefaultUncaughtExceptionHandler`,
  `GetDefaultUncaughtExceptionHandler`. Following the project's established rule (one coclass, one `Class` interface,
  `@Involve interface como::core::IThread` hangs it on `CThread`).
- `libcore/cdl/como/core/IUncaughtExceptionHandler.cdl` (new): `UncaughtException([in] IThread* t,
  [in] ECode error)` — what Java hands over is a `Throwable`, and this library answers a failure with an `ECode`, so the second parameter is that code.
- `IThread.cdl`: the instance `SetUncaughtExceptionHandler`/`GetUncaughtExceptionHandler`.
- `Thread.h/.cpp`: `mUncaughtHandler` (one per thread) + `sDefaultUncaughtHandler` (static, locked),
  `DispatchUncaughtException(ECode)`; a failure of `Run()` in `NativeThread.cpp` is no longer dropped, and is handed to
  `DispatchUncaughtException` — if this thread has a handler, use this thread's, otherwise use the default, and if neither exists, write the stack out the way Java does.
  Those four original statics were changed to instance implementations of `ThreadStatic::Class` (the statics of the same name were deleted, so they do not share a name and parameters with the interface methods),
  and the runtime part of `HoldsLock` was gathered into the private `HoldsLockOf`.

**Fixed along the way**: `Logger::E("Thread", "%p is not an object.")` inside `Thread::NativeHoldsLock` — **the format string
has one `%p` and no argument** (what is printed is garbage), and this is a boundary condition and should not be output as ERROR. Changed so that both null and "not an object"
answer false (Java answers NPE for null, and the interface layer already answers NPE).

**Criterion** (five, all in `testThreadCli`): `WhetherTheThreadThatAsksHoldsTheMonitorOfAnObject`
(not held is false, held is true, released is false again, a null pointer answers NPE), `HowManyThreadsAreGoingAndWhichOnesTheyAre`
(≥1, after starting one background thread ≥2, `Enumerate` can find it, an array of length 0 is not written),
`TheStackOfTheThreadThatAsksCanBeWrittenOut`, `WhatAThreadDoesWithAFailureOfItsWork`
(set/get, another thread does not have it, **when a thread that is running fails the handler really is called**, carrying that thread and that code, and after it is cleared there is none),
`WhatEveryThreadDoesWithAFailureOfItsWork` (the default handler takes effect for a thread that has no handler of its own,
a thread that has its own handler does not take the default, and after clearing it goes back to having none).

**The cost (the same rule as B157)**: `.cdl` was touched, so after `make libcore` every test directory's
`libcore.cpp` and `_cdlc_generated_all.*` were deleted, and both trees were fully built once (about 25 minutes). Also stepped on a variant of an old pit:
`bin/target/<configuration>/inc/como/core/Thread.h` is a COPY, and when `make libcore` fails it is not refreshed,
so `_como_core_CThread.cpp` kept saying "CThread is an abstract class" by the old header; running `make deploy_libcore_core_headers`
once was enough.

### 6.120 The stack of `Thread` and the context class loader: the wrong thread was asked (B165, 2026-10-31)

Source: the four `test_getStackTrace`,
`test_getContextClassLoader`, `test_setContextClassLoader`, and `test_countStackFrames` in `harmony-tests/.../java/lang/ThreadTest.java` (38 methods).
`testThreadCli` 13 → **15 cases**.

**B165: `getStackTrace()` answers the caller's stack no matter which thread is asked.** `this` is unused from start to finish in the implementation: it directly
`CStackTrace::New()`s and grabs the current thread's frames. So a thread that has never been started hands back the caller's frames (Java is **an empty array**),
a thread that has finished does the same, and asking another thread that is running also hands back **the caller's** frames — a question about another thread was answered
as a question about oneself. The change is in two layers: not alive answers an empty array; not the caller answers an empty array (this runtime's stack cannot walk another thread).

**Still different from Java, recorded as it is**: the stack of another thread that is **alive**, Java answers its own frames, and this library answers an empty array. Really answering it
would mean giving the runtime a native ability to "pause another thread and walk its stack" (Java relies on `Thread.suspend`/signals), and that is not in this batch.

**The context class loader**: not one of this family had been asked before. Filled in by Java's semantics — **a new thread inherits the creator's**
(`new Thread()` inherits), **a setting affects only itself**, it can be cleared, and clearing it does not affect anyone else. When writing the first version of the case, "threads
do not affect each other" was written as "a thread just created ought not to have the same loader", and Java's inheritance semantics rejected that. It was changed to "a child thread the creator made before the change
holds the one it inherited" — this is the only "the case was written wrong first" record of this batch.

**`CountStackFrames`**: both Java and Android throw `UnsupportedOperationException` (deprecated). This library, by the contract of
`IThread.cdl`, answers "the length of `GetStackTrace`"; harmony's `test_countStackFrames` also only requires
"does not throw". What the case pins is "the two are equal", and the difference from Java/Android is written in the comment.

### 6.119 The `java.util.regex` family: `toString`, group numbers, the replacement string (B164, 2026-10-31)

Source: `harmony-tests/.../java/util/regex/MatcherTest.java` (42 methods) and `PatternTest`;
ground truth is taken from the local JDK 17 (`/tmp/como-probe/RE.java`, `RE2..4.java`). `testRegex` 48 → **54 cases**,
`testTimeZone` 13 → **14 cases**.

**Three kinds of criterion filled in** (not one of them existed before):

1. **An 18-row pattern comparison table**: quantifiers (`a+?`, `a++`, `a{2,}`, `a{0,2}`), groups (the last capture of `(a|b)+`,
   the three layers of `((a)(b))`, `(?:a)(b)`), lookaround (`(?=(a|b)c)`, `(?<=a)b`, `a(?!b)`, `(?<!a)b`),
   the inline flag `(?i)`, the character class `[a-z&&[^bc]]`, `\p{Lu}`/`\p{IsGreek}`/`\p{InBasic_Latin}`.
   **All the same as JDK 17.**
2. **What `$` and `^` mean with multiline on and off** (`testSEOLsymbols`/`testFindDollar`).
3. **`quoteReplacement` and `$`/`\` in the replacement string** (`testQuoteReplacement`, `testAppendSlashes`),
   **`toString`** (`testToString`), **a group number out of bounds** (`testGroupint`).

**What was fixed (B164, four places)**:

- `sb->Append("[pattern=")` in `Matcher::ToString` and `SimpleTimeZone::ToString` passed a **literal**,
  and the `Append(Boolean)` overload of `IStringBuilder` won — the output became `…Matchertruea+b …` and
  `CSimpleTimeZonetrueTest/Zone,…`. All 18 places were wrapped in `String(...)`.
- `Matcher::Group(Integer)` does not check the group number, and `group(1)` on a match that has no group **reads out of bounds** of `mMatchOffsets`.
- Three places in `AppendEvaluated`: a `$` stopped at the end was treated as not written (Java IAE), a trailing `\` answers an out-of-bounds code and logs ERROR
  (Java IAE), and `$12` reads only one digit (Java reads "the longest number that is still a group number", and `$12` when there is only one group is
  group 1 plus a literal `2`). The whole thing was rewritten by Java's way of reading, and two `Logger::E`s were removed.

**Before-change comparison**: changing `SimpleTimeZone`'s `String("[id=")` back to a literal → red (output `CSimpleTimeZonetrueTest/Zone,…`);
the line where `$` stops at the end was green before the change (it is red now). **One thing recorded as it is**: the mutation of a group number out of bounds is **green** — the byte read out of bounds happened to make
`Substring` refuse on its own, and the answer is the same, but that is a coincidence; the point of the guard is "do not even read an out-of-bounds position".

**One toolchain pit (stepped on twice while writing the case)**: C++'s `\x` escape is greedy, and `\xb1b` inside `"a\xce\xb1b"` is **one**
code point (0xB1B), not `\xb1` plus `b` — it has to be written `"a\xce\xb1" "b"`.

### 6.118 The refusals of `Locale.Builder`: 31 rows, one by one (no defect caught), and 17 boundary error logs (2026-10-31)

Source: the `Locale.Builder` family in `luni/src/test/java/libcore/java/util/LocaleTest.java` (Android's own
test, not harmony); ground truth is also taken from the local JDK 17 (`/tmp/como-probe/LB.java`). `testLocaleBuilder` 8 → **10 cases**.

**This family had only "builds successfully" cases before, and not one refusal**: the refusal paths of `SetLanguage`/`SetScript`/`SetRegion`/
`SetVariant`/`SetLanguageTag` had not been asked at all. This batch wrote 31 rows in the shape of BCP 47:

- language: two or three letters, or four to eight (`""`/`en`/`EN`/`abc`/`abcd` accepted; `a`/`e1` refused);
- script: four letters (`""`/`Latn` accepted; `Lat`/`Latin1`/`1234` refused);
- region: two letters or three digits (`""`/`US` accepted; `U`/`USA`/`12`/`1`/`ZZZ` refused);
- variant: five to eight characters, or four starting with a digit (`""`/`POSIX`/`1234` accepted; `POSIX!`/`A`/`vari` refused);
- the whole tag: `en-US`/`zh-Hant-TW`/`en-US-x-foo` accepted; `""`/`en_US`/`en-` refused.

**Result: all 31 rows are the same as JDK 17, and no defect was caught.** One more added, "a locale built from three parts that were given, and
what is built after `Clear()` is empty" — that is the semantics of Java's `clear()`.

**17 boundary error logs cleared along the way**: every refusal path of `InternalLocaleBuilder` had one sentence
`Logger::E("InternalLocaleBuilder", "Ill-formed …")`. These are **expected boundary conditions**, and by this project's rule they should not
be output as ERROR (the user's requirement also says plainly "an expected boundary condition should not be output as an error log"). After these 17 sentences were removed,
the log of the new cases, once run, has **0 lines** of `InternalLocaleBuilder` (13 lines before the change). The behavior is unchanged: 10/10 as before.

### 6.117 `DecimalFormatSymbols`: an international currency code is not just a string (B163, 2026-10-31)

Source: the three families `test_setInternationalCurrencySymbol`, `test_getCurrency`, and `test_setCurrency` in
`harmony-tests/.../java/text/DecimalFormatSymbolsTest.java` (37 methods).
`testDecimalFormatSymbols` 7 → **8 cases**.

Java's `setInternationalCurrencySymbol(code)` does three things: note the code, resolve a `Currency` from the code
(if it cannot be resolved, **answer null**, and do not throw), and when it is resolved, replace the currency symbol with that currency's symbol under the locale. This library did only the first,
so after `setInternationalCurrencySymbol("EUR")`, `getCurrency()` still answered USD,
and after `setInternationalCurrencySymbol("XYZ")` (a code that does not exist) it still answered USD — the currency that was asked and the code contradicted each other.

The change: go through `Currency::GetInstance` by the code (after B158 it already takes only a real currency code), and when it resolves, update
`mCurrency` and update the currency symbol. The criterion is this line outside the family of §6.111: the initial code and currency of US, after `"EUR"`
both the currency and the symbol change, after `"XYZ"` and `"bogus"` there is no currency, and `SetCurrency(nullptr)` is refused (Java NPE).
Before-change comparison: changing the implementation back to storing only the text, four lines red.

**A note along the way**: `setZeroDigit('a')`, `setCurrencySymbol(null)`, and `setInternationalCurrencySymbol(null)`
none of them throw in **JDK 17** (harmony's old expectation is `IllegalArgumentException`), so these three were not written as "ought to be refused".





### 6.116 The same fault on a lock (B162): a timed ask must not take a waiter's turn (2026-10-31)

Source: the `testFairness` family in `jsr166-tests/.../jsr166/ReentrantLockTest.java` and
`ReentrantReadWriteLockTest.java`. `testReentrantLock` 20 → **21 tests**, `testReadWriteLock` 19 → **20 tests**.

After B159 (`Semaphore`) and B160 (`BlockingQueue`) were fixed, the same stretch of code was searched through the tree
(`serving <= ticket` / `serving = ticket + 1`), and two more sites turned up: the epilogue of `ReentrantLock::Take` and
the epilogue of `ReentrantReadWriteLock::Take`. Both are

    if (mFair && mServing <= ticket) { mServing = ticket + 1; }

So on a fair lock, **any** acquisition — including the one that runs out its timeout, and the one that is interrupted — pushes `mServing`
past its own ticket on the way out, and a waiter ahead in line never gets a turn: after the thread holding the lock releases, the waiting thread is not woken.

**Note that `tryLock()` (untimed) is not among them**: it goes through `mMutex.try_lock()` and the owner check on its own, takes no ticket,
and per Java's javadoc is supposed to cut in — the test asks both halves, and only the timed half caught the defect.

**The first version of the change got one place wrong**: `LeaveQueue(ticket)` was replaced along with those two lines, and `testReadWriteLock`
immediately went red on three (`WhatIsCountedForTheThreadThatAsks`, `AReaderDoesNotGoAheadOfAWriterThatIsWaiting`,
`WhatJavaAnswersToEachOfTheseQuestions`) — **leaving the queue and advancing the turn are two different things**, and the former must not be deleted. After putting it back,
20/20. Recorded here: when replacing a stretch of epilogue code, first see what the parts before and after it each do.

**Criterion**: `ARefusedAskDoesNotTakeTheTurnOfAThreadThatWaits` (`ReentrantLock`, both halves: untimed
`tryLock` and `tryLock` with a 50ms timeout), `ATimedAskThatRunsOutDoesNotTakeTheTurnOfAWriterThatWaits`
(the write lock of `ReentrantReadWriteLock`). **Before-change check**: the `ReentrantLock` half was red before the change (the waiter's `Join` timed out);
`ReentrantReadWriteLock` was checked with a mutation — after swapping the old form back in, the test **hung** (300-second timeout), not merely red.

### 6.115 Fair turns on a bounded queue, and the step where `addAllAbsent` hands over the copy (2026-10-31)

Source: `jsr166-tests/.../jsr166/ArrayBlockingQueueTest.java` (49 methods) and
`CopyOnWriteArrayListTest.java`. `testArrayBlockingQueue` 11 → **12 tests** (the bulk test in `testCopyOnWrite` was
added in the previous batch; in this batch it caught a real race).

**B160: a fair queue's turn is taken by "an ask that did not succeed".** `CArrayBlockingQueue` and `CLinkedBlockingQueue`
share `BlockingQueue` (the comment in the `.h` says exactly that). It uses two sets of tickets: one for put, one for take.
`CanPutIn`/`CanTakeOut` require `serving == ticket` when fair. The problem is that **every** take/put takes a ticket,
including `offer`/`poll` with `nanos == 0` (they `break` out immediately), the one that times out, and the one that is interrupted —
and `Advance` is `if (serving <= ticket) serving = ticket + 1;`, so these "come and leave" calls
push `serving` past their own ticket, and **the ticket of a waiter ahead in line is never reached**. A later `take`/`put` that frees a
slot or an element cannot wake it either. This and the `Semaphore` site (B159) are two implementations of the same fault.
The fix has the same shape: `Leave(serving, ticket, departed)` — advance, and skip tickets that have already left, only when it is one's own turn;
one further back records its own ticket in `mPutDeparted`/`mTakeDeparted`.

Criterion: `ARefusedAskDoesNotTakeTheTurnOfAThreadThatWaits`, both halves (the put side and the take side) with a 5-second
`Join` cap; before the change both halves were red (the waiter's `Join` timed out, and what remained in the queue was not its element).

**B161: the step where `addAllAbsent` hands over the copy is outside the lock.** The comment on `TakeTheCopy` already says "the caller holds the lock:
copying and handing over must be the same step", and `AddAllAbsent` is the **only** caller that puts it outside the lock block (the other twelve are all
inside the lock). When two threads `addAllAbsent` the same element at the same time, both answer "put in 1", and one of the two updates is overwritten;
when the elements differ, that is a real data loss.

This defect **showed up under a full-load run of the whole suite**: the test alone is green (the window is too narrow). It went red once in the 24-way parallel whole suite
(the sum of the answers = 2). The fix: move handing over the copy into the lock block. After the fix, 15 runs in a row were all green, and the whole suite had 0 failed.

This batch also walked through the order "test first, then change the code": B160 was red first, then fixed; B161 had a test first, then the parallel whole suite
forced it red, then it was fixed.

### 6.114 Fairness of `Semaphore`: who came first, who may cut in, who left and does not hold a place (2026-10-31)

Source: `testFairLocksFifo` and its family in `jsr166-tests/.../jsr166/SemaphoreTest.java`
(88 methods in the class, half of them `_fair` variants). `testSemaphore` 15 → **18 tests**.

The `Semaphore` family had already been migrated quite fully (construction, `tryAcquire` and its timeout, the six interruptible/uninterruptible waits,
queue counts, `drainPermits`, `release(n)`, take-and-return on the same thread and across threads, fair first-come-first-served). This batch fills in
**two rules finer than "first come, first served"** from that jsr166 family. Both were written as failing tests before the code was changed:

1. **"Untimed `tryAcquire()` does not honor fairness"** (Java's `Semaphore` javadoc, in its own words: *untimed
   `tryAcquire()` invocations do not honor fairness settings*). On a fair semaphore, when one thread is waiting for
   three and only one is in hand, another thread's `tryAcquire()` **should take that one** (cut in),
   while `tryAcquire(permits, 0, unit)` and `tryAcquire(permits, timeout, unit)` **should not**.
   Before the change: this side treated both as "queue", and the one cutting in was refused — one permit was plainly in hand, yet the answer was "none".
2. **"An ask that did not succeed must not take the turn of a thread that is waiting".** The fair implementation uses tickets:
   take a ticket on entry, and `mServing` points at whose turn it is. Before the change, **any** acquire (including one doomed to fail) took a ticket and,
   on the way out, pushed `mServing` past its own ticket — so a waiter ahead of it never reached its own ticket,
   and **releasing permits did not wake it either**. This is a real defect caught in this batch (before the change the new test hung here, and went red after a 20-second timeout).

**The fix** (`Semaphore::Take` and `CanTake`): acquires split in two — the queueing kind takes a ticket and is served by ticket; the cutting-in kind
(the two untimed `tryAcquire`s) **takes no ticket and does not move `mServing`**, and takes only when "this many permits are in hand".
Leaving the queue is handled by position: if it is one's own turn, advance the ticket by one; if one is further back, record one's own ticket in `mDeparted`.
`SkipDepartedTickets()` skips tickets that have already left while advancing — so a turn is not kept for a thread that has already left,
and the place of the one ahead is not taken either.

**`toString` (jsr166's `testToString`)**: `Semaphore` originally had no `ToString` of its own; what came back was
`Object[0x…], Class[…CLSemaphore]`; Java is `super.toString() + "[Permits = n]"`. After adding it
(`Object::ToString` for the name, then `[Permits = n]`, negatives written as they are), this family is pinned as well.

**Criterion**: `testSemaphore` 15 → **18 tests**
(`AFairOneLetsAnUntimedAskInAheadOfAWaiter`, `AFairOneKeepsTheTurnOfAWaiterThroughAnAskThatFails`,
both with a 20-second `Join` cap, so if the implementation degrades into a hang the test is red rather than hanging the test process).
**Before-change check**: both tests were run before the change and were red (the first: `TryAcquire` answered false and the permit count was still 1;
the second: after releasing two, the waiter never obtained them, and `Join` timed out).

### 6.113 The mock family of `CharsetTest`: a `Charset` derived on the test side, and twelve questions now have answers (2026-10-31)

Source: the 12 methods in `harmony-tests/.../java/nio/charset/CharsetTest.java` that "build a Charset subclass of their own"
(`testConstructor_*` seven of them, `testAliases_*` two, `testCanEncode`, `testIsRegistered`,
`testDisplayName_Locale_Null`, `testEncode_String_NullEncoder`, `testDecode_NullDecoder`,
`testEquals_Null`, `testEquals_NonCharsetObject`, `testCompareTo_Null`). `testCharset` 19 → **24 tests**.

**Why they were not there before**: the six mandatory charsets in this library cannot stand in for these — their names and aliases come from ICU, and a codec can always
be built, whereas these ask about the kind of charset "whose name and aliases are whatever it says, and which may have no codec". Java's tests
derive `MockCharset`; this batch does the same thing on the test side: `class MockCharset : public Charset`, implementing
the three things `Charset` leaves for someone to fill in (`NewDecoder`, `NewEncoder`, `Contains`), with the constructor forwarded to
`Charset::Constructor(name, aliases)`. For that, `Charset.h` and the `StandardCharsets.h` it includes were
added to the deploy list (`Charset.h` is `COM_PUBLIC`; before this it lived only in the source tree, and the test process could not get it).

**What this family pins** (all Java contracts, checked one by one against JDK 17 / harmony):

- the name and the display name are the ones given at construction; `displayName(null)` does not change the answer (Java does not throw either);
- aliases are a **set**: duplicates among the seven are reduced to four, and the set **does not contain the canonical name** (unless the caller wrote it into the alias table);
- the alias set that comes back **cannot be modified** (Java `UnsupportedOperationException`; here `Clear` answers failure and the size is unchanged);
- a name that is not a charset name (empty string, `-123`, `1%%23`, `a b`, non-ASCII) is refused; any one illegal alias is refused too;
- when there is no codec, `encode(String)` / `decode(ByteBuffer)` answer `E_NULL_POINTER_EXCEPTION`
  (Java is NPE at these two sites);
- `equals(null)` and `equals(not a charset)` answer false, `compareTo(null)` answers NPE, and two with the same name are the same one.

**Two "kinds of refusal" differ from Java, recorded as they are**: `Charset::Constructor(null)` is
`NullPointerException` in Java and `E_ILLEGAL_CHARSET_NAME_EXCEPTION` here (this library has only one
refusal code for "a name that is not a name"); a null element in the alias array is the same. Distinguishing the two in a test would require an error-code channel on the constructor.

**One site fixed along the way**: `Charset::CompareTo(nullptr)` originally answered `E_ILLEGAL_ARGUMENT_EXCEPTION`, while Java is
NPE and elsewhere in this library (`CInteger::CompareTo`) it is also NPE — changed so a null answers `E_NULL_POINTER_EXCEPTION`.

### 6.112 `java.nio.CharBuffer.read(CharBuffer)`: a method that could not be reached was added to the interface, four questions and four answers (2026-10-31)

Source: the `testReadLCharBuffer` family in `harmony-tests/.../java/nio/CharBufferTest.java`
(in Java, `read` exists only on `CharBuffer`; the other typed buffers do not have it). `testTypedBuffers` 20 → **21 tests**.

**What this batch touched is `.cdl`**: `Read` originally existed only on the C++ class (`ECode Read(ICharBuffer*, Integer&)`),
and `ICharBuffer.cdl` did not have it, so **a caller outside the library could not reach it** (the same kind of empty shell as B124).
The cost of adding it to the interface is the fixed sequence: `make libcore` (regenerate metadata and headers) →
`find $OUT_PATH/test -name libcore.cpp -delete` (and with it `_cdlc_generated_all.{h,cpp}`) →
rebuild the whole tree; the release tree and the aubsan tree each once (about 25 minutes in all). The contract is written in the cdl comments:

- hand over as many as will fit, the ones the source is about to give up; if the source is empty, answer −1;
- a read-only target buffer answers `E_READ_ONLY_BUFFER_EXCEPTION` (Java `ReadOnlyBufferException`), and **the source is not moved**;
- a target that is itself answers `E_ILLEGAL_ARGUMENT_EXCEPTION` (Java IAE);
- a target that is not there answers `E_NULL_POINTER_EXCEPTION` (Java NPE).

**What it looked like before the change**: `Read` discarded the answer of `target->Put(this)`. The read-only-target question still answered "read n" while not one
arrived; the null question **segfaulted** (`IBuffer::Probe(target)->Remaining(...)` read a null directly).

**Before-change check**: discard `Put`'s answer → the read-only line goes red (answers 0 instead of `E_READ_ONLY_BUFFER_EXCEPTION`,
that is `0x8001030a`); drop the null check → **rc=139**. **The mutation for reading into itself was green** — `CharBuffer::Put`
also refuses `src == this`, so that early return is "refuse first, do not touch limit", not the only defense. The test still pins it
(the behavior is correct; it is correct for a reason other than that line alone).

**One behavior that did not change, also written into the test**: ask again when the source is already empty, and the answer is −1 and nothing is read (Java's `read`
answers −1 when `remaining() == 0`).

### 6.111 `java.util.Currency`: a test class of 14 methods, and three places that "should have refused and did not, should have checked and did not" (2026-10-31)

Source: `harmony-tests/src/test/java/org/apache/harmony/tests/java/util/CurrencyTest.java`
(`public void test*` , **14** in all). New directory `test/libcore/como/util/currency`,
target `testCurrency`, **5 tests**. Ground truth taken from the local JDK 17 (`/tmp/como-probe/CUR.java`, `CUR2.java`).

**Migrated (by Java method name)**: `test_getInstanceLjava_lang_String`,
`test_getInstanceLjava_util_Locale`, `test_getInstance_illegal_currency_code`, `test_getSymbol`,
`test_getSymbolLjava_util_Locale`, `test_getSymbol_38622`, `test_getDisplayName_locale_us`,
`test_getDisplayName_locale_de`, `test_getDisplayName_null`, `test_getDefaultFractionDigits`,
`test_getNumericCode`, `testGetAvailableCurrencies`, `test_nullLocales`.

**Two that were not migrated**: `test_getSymbol_fallback`, and `test_getDisplayName_noLocaleArgument` /
`test_getSymbol_noLocaleArgument` — these three depend on **changing the global default** such as `Locale.setDefault(Locale.US)`
(tests affect one another). This library has `Locale::SetDefault`, but changing the default inside the test process makes other tests in the same batch
(`DecimalFormatSymbols`, `Calendar`) follow the change; `testSerialization` needs Java serialization,
and this library's `ISerializable` is a different contract, so it does not apply.

**The "more than one answer" form for symbols and names**: CLDR data differs by version (harmony itself writes "Java is `\uffe5`,
Android is `\u00a5`"), so the symbol test is written, in harmony's old way, as a table that "allows several shapes"
(`{ "$" }`, `{ "€", "EUR" }`, `{ "¥", "￥", "JPY" }`, and so on), while **names** only assert "contains `US` and
`Dollar`" and "the names of the two locales differ" — they do not assert CLDR's exact wording.

**Three sites fixed (each with a before-change check)**:

1. **`GetInstance(String)` accepted any code** (filed under known-issues **B158**). Java accepts only "three uppercase letters
   that are in the ISO 4217 table" (`XXX`, the "no currency" code, counts too). `""`, `"bogus"`, `"usd"`, `"US"`,
   `"AAA"`, `"XYZ"` all answer `IllegalArgumentException`; this library's original `GetInstance` went straight to
   `new Currency(code)`, so `getInstance("bogus")` handed back "a currency named bogus", and every later question
   asked ICU about bogus and got defaults. The change: check the shape first (3 of `A`–`Z`), then the table (`ICU::IsKnownCurrency`;
   the table is read once from `ucurr_openISOCurrencies` and cached, and `XXX` is allowed on its own). Unqualified answers nullptr.
   **Before-change check**: take the check out, and `ACodeThatIsNotOneIsNoCurrency` is **red on 11 lines**.
2. **`GetInstance(ILocale*)` did not check for null → segmentation fault**. The first statement `locale->GetCountry(...)` dereferences;
   Java is NPE. **Before-change check: as soon as the test reached this statement the process was gone (rc=139)**.
3. **`GetDisplayName(ILocale*)` did not check for null → segmentation fault**. It handed the null to `ICU::GetCurrencyDisplayName`,
   which dereferences while taking the language tag. Java is NPE. **Before-change check: likewise rc=139**.

Also cleared two `Logger::E` sites (`GetSymbol(null)` and the branch in `GetInstance` where ICU cannot find the currency) —
both are boundary conditions, already answered by the return value, and should not also report ERROR.

**One place that still differs from Java, on record**: when the country code itself is illegal (a retired code such as `Locale("", "ZR")`),
Java throws `IllegalArgumentException` while this library answers nullptr; "this country has no currency" (`Locale("", "AQ")`)
Java answers null — the two answers are the same nullptr in this library's `GetInstance(ILocale*)` (it returns `AutoPtr`, with no error-code channel).
Separating them would mean adding an error-code channel, which is an interface change, recorded in B158 and not done.

### 6.110 The step-by-step interface of the codecs: first supply "build a character buffer", then ask the state machine (2026-10-30)

Source: `harmony-tests/.../java/nio/charset/CharsetDecoderTest.java` (28 methods) and
`CharsetEncoderTest.java` (29 methods). On the Android side these two classes are **abstract base classes**.
Each concrete subclass (`UTFCharsetDecoderTest`, `ISOCharsetDecoderTest`, and so on) only hands over "which charset"
and "a sample of bytes"; the questions themselves are the same. Here they are asked for the `UTF-8` subclass. New directory
`test/libcore/como/io/charset/coder`, target `testCharsetCoder`, **18 tests**.

**The layer added first: `CharBufferFactory` (`libcore/inc/como/io/CharBufferFactory.h`).**
The step-by-step `Decode(bb, cb, endOfInput, result)` / `Encode(cb, bb, endOfInput, result)` /
`Flush` all require **the caller to bring** the output buffer. Although the `CharBuffer` class is `COM_PUBLIC`, its header
was not deployed to `inc/`, so the test side could not build even one character buffer — which means this whole family of methods
**could not be asked** from outside the library (none of the 28 methods of `CharsetDecoderTest` could be migrated before, and the reason is here). The addition matches
`ByteBufferFactory`: a factory that only forwards (`Allocate` and four `Wrap`s), and the header goes into `COPY`.

**Migrated (14 Java method names)**: `testDefaultValues`, `testOnMalformedInput`,
`testOnUnmappableCharacter`, `testReplaceWith`, `testDecodeByteBuffer`,
`testDecodeByteBufferException` (the malformed-input half), `testDecodeByteBufferCharBuffer` (including
the question in `testDecodeByteBufferCharBufferReadOnly`), `testFlush`, `testFlushIllegalState`,
`testResetIllegalState`, `testDecodeFacadeIllegalState`, `testDecodeTrueIllegalState`,
`testDecodeFalseIllegalState`, `testEncodeCharBuffer`, `testEncodeCharBufferByteBufferboolean`,
`testEncodeFacadeIllegalState`, `testEncodeTrueIllegalState`, `testEncodeFalseIllegalState`,
`testFlushAfterConstructing`, `testSimpleDefaultValue`/`testDefaultValue`, `testReplacement`,
and four `test_isLegalReplacement_*`.

**Not migrated**: `testCharsetDecoder`/`testCharsetEncoderCharsetfloatfloat*` and all `testImpl*`
(those require deriving `CharsetDecoder`/`CharsetEncoder` oneself and implementing `DecodeLoop`/`EncodeLoop`; that is
the foundation of a mock, not something fixed by changing assertions); the eight `testDecodeCharBufferByteBuffer*Exception`
(those require building a read-only output buffer and a "half a character" input, which belongs to the charset mapping itself, and is left to each charset's own batch).

**Two sites fixed (each with a before-change check)**:

1. **The step-by-step entries did not check for null — a segmentation fault straight away** (filed under known-issues **B139**). `Decode(bb, cb, eoi, r)`,
   `Flush(cb, r)`, `Encode(cb, bb, eoi, r)`, and `Encode`'s `Flush(bb, r)` hand the buffer to
   ICU at the door, and a `nullptr` is read as-is; Java is `NullPointerException` at all four sites. **Before-change check: the first line of the new test,
   `Decode(nullptr, ...)`, took the process away (rc=139, no summary line)**; after the four checks were added, 13/13.
2. **`CharsetEncoder::IsLegalReplacement(null)` answered "legal"**: an empty array and a sequence that is not short of bytes are both legal
   (JDK 17 measured: `isLegalReplacement(new byte[0])` and `{'a','b'}` both answer true, which differs from the
   comment in that harmony test saying "UTF-8 throws on the RI". Ground truth is taken from the JDK), but **"not an array" is NPE in Java**,
   and this side's `ByteBuffer::Wrap` treated it as an empty sequence and answered true. Changed to check `IsNull()` first.

**A family of logs cleared along the way**: fifteen `Logger::E` sites for "argument is illegal" in `CharsetDecoder`/`CharsetEncoder`/`CoderResult`
(null action, null replacement, replacement string too long, non-positive average/max, non-positive length) —
these are already answered with error codes. They are boundary conditions, not errors, and by the rule in this project they should not also report ERROR.

**Two numbers that "differ from the desktop JDK, but match Android"** (written into the test comments, so a later reader does not treat them as defects):
the UTF-8 decoder's `averageCharsPerByte`/`maxCharsPerByte` are **1/3 and 2** (Android's
`CharsetDecoderICU` uses the average reported by ICU and the constant `MAX_CHARS_PER_BYTE = 2`); the JDK's are 1 and 1;
the encoder's `maxBytesPerChar` is **3** (the JDK's is also 3, `averageBytesPerChar` is 1.1, and ICU differs a little).


**The second half of the same batch: each charset's own samples (4 of the last 5 tests).** Each concrete subclass of `CharsetDecoderTest`
only hands over "a run of bytes + the text it should decode to". Moving these four runs over pins the mapping itself as well:

- the sample from `UTFCharsetDecoderTest`/`UTF8CharsetDecoderTest` — `" buffer "` + `"Маcюля"` + `" "` +
  `U+611B`. Both the decode direction and the encode direction match (`2062756666657220d09cd0b0d181d18ed0bbd18f20e6849b`).
- the same sample with a `0xD8` in front (called `getMalformedByteBuffer` over there): **REPORT answers malformed, IGNORE skips it,
  REPLACE writes one U+FFFD**. Note that the "convenience decode" `Charset::Decode` sets both actions to REPLACE at the door,
  so asking REPORT requires one's own `NewDecoder` and then `Decode(bb, cb)`. Otherwise the error is never seen (this one made me go red for a round first).
- two single-byte charsets walk **all 256 bytes from 0x00–0xFF**: ISO-8859-1 answers `U+00xx` for every byte,
  US-ASCII hands 0x7F and below through unchanged, answers one U+FFFD each for 0x80 and above under REPLACE, and under REPORT answers malformed on the first
  0x80.
- `UTF-16` / `UTF-16BE` / `UTF-16LE` / `x-UTF-16LE-BOM`, four of them, do a **round trip**: the bytes the encoder writes
  are read back by the same charset's decoder and are still that text (including four-byte CJK and two-byte Cyrillic).

**A gap that was measured and then fixed (B144)**: **a character outside the basic plane does not get through the ICU layer** — measured,
`decode("f09d849e")` (U+1D11E) hands back two **unpaired surrogates** (the `CharBuffer` holding them has an empty `ToString()`
as well), and `encode(U+1D11E)` writes only `ed849e` (the code point is truncated to the low 16 bits). The root is that
`NativeConverter::Decode/Encode` accounts in **UTF-16 code units**, while this library's `Char` is a **code point**, and the conversion is
"one `Char` ↔ one code unit". The fix is in four places: open the decode buffer at `2*room` code units, then combine surrogate pairs, and hand back the code-point count by code point;
the encode side splits pairs in reverse and converts the offset that comes back into code points; a code point that does not fit goes into `CharsetDecoderICU`'s `pending`
(handed out first next time, the same approach as Java's `CharsetDecoderICU`); the convenience-decode loop takes one more step even when the bytes have been read to the end.
Criterion `ACodePointAboveThePlaneIsOneChar` (decode one code point, encode back to four bytes, and three in a row walk through in three steps using a buffer that holds only one
character at a time). **Two existing expectations changed with it (disclosed)**: `inputstreamreader`'s `kExpected`
used to write U+1F600 as two surrogates, and in `SteppingThroughADecode…` "what does not fit stays in the input" became
"stays in the decoder".

**5 mutation groups, all red** (`/tmp/como-probe/mut_coder.py`, dropping one sentence each from the four null checks and from the null check in `IsLegalReplacement`):
the `decode-step` and `encode-step` groups are **SIGSEGV (rc=139)**, and the `encode-flush`,
`legal-replacement`, and `decode-flush` groups are assertion-red. The first version of `decode-flush` was green — because the test
never flushed a decoder with `nullptr`. It turned red only after one sentence was added (**if a mutation does not turn red, first look at whether that question was ever written**).

### 6.109 `java.util.Observable`: the three remaining questions, and one place that "asks a field instead of asking the question" (2026-10-30)

Source: `harmony-tests/.../java/util/ObservableTest.java` (`public void test*`, **10** in all).
`testObservable` 3 → **5 tests**.

The original three tests (`TestAddAndDeleteObserver`, `TestNotifyObservers`, and the 15-line
`WhatJavaAnswersToEachOfTheseTellings`) already cover construction, add and delete, the count, and the order of notification
(**reverse order**, the same as Java), clearing the flag after notification, deleting oneself, and joining in the middle. This batch fills the three places those did not ask:

1. **`test_observableWithOverridenHasChanged` (http://b/28797950)** — this one is not a supplement.
   It is a **real defect**: Android's `Observable.notifyObservers` is written `if (!hasChanged()) return;`
   (with an `// Android-changed` note in the source), so that "a subclass that overrides `hasChanged()` still follows its answer";
   this library read the field `mChanged`, so such a subclass never received a single notification. The fix is to replace that statement with
   `HasChanged(changed)` (that lock is reentrant). The step that clears the flag likewise goes through `ClearChanged()`.
   **Before-change check**: swap `mChanged` back in, and the new test `AnObservableThatAnswersItChangedIsNotified` goes red in three places on the spot
   (`mCount` 0, `mObservable` NULL, and the second time still 0).
2. **The null half of `test_addObserverLjava_util_Observer`** — Java answers `NullPointerException`,
   this library answers `E_NULL_POINTER_EXCEPTION` and does not move the observer set by one; along the way that `Logger::E`
   was removed (the caller handing in a null is a boundary condition, already answered with an error code, and should not also report an ERROR log).
3. **The null half of `test_deleteObserverLjava_util_Observer`** — `deleteObserver(null)`
   is "delete one that is not there", answers `NOERROR`, and the count is unchanged.

**Two that were not migrated** (`test_Constructor`, `test_countObservers`, `test_deleteObservers`,
`test_hasChanged`, `test_clearChanged`, and `test_notifyObserversLjava_lang_Object` were in fact all
asked inside the three tests above; they are just not aligned one test per method): `Observable`'s
`setChanged()`/`clearChanged()` are **protected** in Java, and on the C++ side of this library they are protected too.
The tests call them by deriving `TestObservable`/`ToldObservable` — the same approach as Java's `TestObservable`,
so this family left no gap.

### 6.108 `java.nio.charset.Charset`: a test class of 71 methods, and three places that "answered, but there was nothing" (2026-10-30)

Source: `harmony-tests/src/test/java/org/apache/harmony/tests/java/nio/charset/CharsetTest.java`
(`public void test*`, **71** in all). `testCharset` 2 → **18 tests**.

**Migrated (by Java method name)**: `test_UTF_16`, `test_UTF_16BE`, `test_UTF_16LE`,
`test_x_UTF_16LE_BOM`, `test_UTF_32`, `test_UTF_32BE`, `test_UTF_32LE`,
`test_X_UTF_32BE_BOM`, `test_X_UTF_32LE_BOM` (nine encode/decode tables, 22 lines in all),
`test_EUC_JP_replacement_character`, `test_SCSU_replacement_character`,
`test_Shift_JIS_replacement_character`, `testEncode_String_Unmappable`,
`testEncode_CharBuffer_Unmappable`, `test_forNameLjava_lang_String`,
`testRequiredCharsetSupported`, `test_have_canonical_EUC_JP`,
five `testIsSupported_*`, five `testForName_*`, `test_defaultCharset`, `testToString`,
four `testEquals_*`, `testHashCode_DiffCharsetClass`, two `testCompareTo_*`,
`test_allAvailableCharsets`, `test_isRegistered`, `test_42769`,
`testDecode_NullByteBuffer`, `testEncode_String_NullString`, plus three written here
(`EveryAliasOfARegisteredCharsetIsThatCharset`, `NothingIsNeitherEncodedNorDecoded`,
`WhatAnEncoderAndACharsetAreAskedAboutEachOther`). The last one is `CharsetEncoder.canEncode`
(five code points × six charsets, plus empty text and Chinese text) and `Charset.contains` (six pairs), checked line by line against Java's
JDK 17 answers, **and not one differed**: this library's `CanEncode` and `Contains` were already right (`Contains` goes through ICU's
`ucnv_compareNames` family). This test only pins them from here on.

**Not migrated (18, and there are only two reasons)**:

- **Requires building a `Charset` subclass oneself**: seven `testConstructor_*`, `testAliases_Multiple`,
  `testAliases_Duplicate`, `testCanEncode`, `testIsRegistered` (the two that mock),
  `testDisplayName_Locale_Null`, `testEncode_CharBuffer_Normal`, `testEncode_String_Normal`,
  `testEncode_CharBuffer_NullCharBuffer`, `testEncode_String_NullEncoder`,
  `testDecode_Normal`, `testDecode_Malformed`, `testDecode_NullDecoder`,
  `testCompareTo_Null`, `testEquals_Null`, `testEquals_NonCharsetObject`. Java uses
  `MockCharset extends Charset` to build a charset "whose name is whatever it says, and whose codec it supplies itself";
  COMO's `Charset` is an abstract class in libcore (`NewDecoder`/`NewEncoder`/`Contains` are pure virtual,
  `Constructor` is protected). Deriving it in the test process means writing those three together with the reference count,
  and what these tests ask (the boundary of name legality, dedup and immutability of aliases, NPE when the encoder is null)
  **cannot be asked on the existing charsets** (their aliases come from ICU, and an encoder can always be built). Left for the next batch.
- **Requires registering a CharsetProvider**: `testIsSupported_And_ForName_NormalProvider`,
  `testAvailableCharsets_NormalProvider`, `testForName_DuplicateWithBuiltInCharset`,
  `testForName_withProviderWithRecursiveCall`. COMO's provider goes through `ServiceLoader`
  (`ICharsetProvider`). There is no provider service anywhere in the tree, and the tests have no registration entry either.

**Two places where "the old expectation is already out of date"** (ground truth taken from the local JDK 17, not copied from harmony):
when `UTF-16BE` decodes `fffe…` and `UTF-16LE` decodes `feff…`, **Java now hands back U+FFFE**
(at the encoding level it is U+FFFE, not an error). The expectation in that harmony copy is U+FFFD. The test is written to the JDK.

**Three sites fixed (each change has a before-change check)**:

1. **B139: `Charset.encode(String)` / `encode(CharBuffer)` / `decode(ByteBuffer)` were dead.**
   `ThreadLocalCoders::DecoderFor`/`EncoderFor` were two empty stubs of `return nullptr;`.
   `Charset::Decode`/`Encode` got a null, did nothing, and still answered `NOERROR`, leaving the out-parameter on a null pointer.
   The change: implement `ThreadLocalCoders` as a cache that "keeps one per thread, per charset" (the same approach as the Java class of the same name).
   `Charset::Decode`/`Encode` check for null and hand the codec's answer back;
   `CharsetDecoder::Decode(bb,cb)` and `CharsetEncoder::Encode(cb,bb)` each gained one null check
   (their original first statement was `IBuffer::Probe(bb)->Remaining(...)`).
   **Before-change check**: swap the two stubs back and rebuild, and all 13 lines of the 16-bit table are **red on every line at
   `bb != nullptr`/`cb != nullptr`** (26 sites); `Decode(nullptr)` answers `0` instead of
   `E_NULL_POINTER_EXCEPTION`.
2. **B140: one name, two objects, and the registry still held names that forName itself refuses.**
   `Cache` takes `ICharset*` by value, and what it replaced was its own local variable (`forName("UTF8") != forName("UTF-8")`);
   `NativeConverter::CharsetForName` does not look at the refusal from `CharsetICU::Constructor`, so those ICU
   converters that exist only for ICU itself (`UTF-16,version=1/2`) entered the registry with an **empty name**;
   `AvailableCharsets` built the table by bypassing `Lookup`, so the table contained `KSC_5601` (forName answers `EUC-KR`)
   and `TIS-620` (forName answers `x-TIS-620`).
   **Before-change check**: the two aliases `ASCII` and `ISO8859_1` were each two different pointers; the first entry in the registry was an empty name;
   two lines for `KSC_5601`/`TIS-620`, "the name in the table ≠ the name that comes back from forName".
3. **B141 (only the UTF-16 half was fixed)**: Java's `UTF-16` is big-endian plus a big-endian BOM. ICU's `UTF-16`
   is the platform byte order (little-endian on x86). The one Java wants is called `UTF-16,version=2` inside ICU.
   `CharsetICU` now opens the converter under that name — the 13 lines of the 16-bit table match Java line by line.
   **The UTF-32 family has no ICU counterpart** (four-byte code points plus a BOM policy). Five places still differ from Java,
   and the two `X-UTF-32*` names do not exist at all. Both are recorded in B141 and in the table below.

**This batch's mutation check (`/tmp/como-probe/mut_cs.py`, one site per group, rebuild libcore, run `testCharset`)**:
7 groups turned red, 3 groups are equivalent (explained line by line), plus two re-checks that "take both layers of defense down together".

| Mutation | Result |
|---|---|
| `ThreadLocalCoders::DecoderFor` swapped back to `return nullptr;` | red (all 13 lines of the 16-bit table on `cb != nullptr`) |
| `ThreadLocalCoders::EncoderFor` swapped back to `return nullptr;` | red (the same, `bb != nullptr`) |
| `Charset::Cache` does not hand back the canonical-name copy | red (two lines of `TheRequiredNamesAndTheirAliases`, "two different pointers") |
| `AvailableCharsets` routed back through `NativeConverter::CharsetForName` | red (the `KSC_5601` and `TIS-620` lines) |
| `CharsetICU` does not map `UTF-16` to `UTF-16,version=2` | red (`encode UTF-16 "a٦"` answers `fffe61006606`) |
| `Charset::Decode` with the null check removed | green — **equivalent**: the `CharsetDecoder::Decode(bb, cb)` layer checks too (drop both and it is `SIGSEGV`, rc=139) |
| `Charset::Encode` with the null check removed | green — the same (drop both and it crashes the same way) |
| `Charset::Encode` with the codec's answer replaced by `NOERROR` | green — **this batch's tests have not caught it yet**: every encode in the table succeeds, and there is no "fails halfway through an encode" line that would show it; recorded here as it is |
| `CharsetForName` does not skip an empty canonical name | green — equivalent: `CharsetICU::Constructor` and `AvailableCharsets` each still block it (drop all three, and `AnIllegalName…` goes red: `UTF-16,version=1` is accepted as a charset) |

**5 lines that differ from Java and therefore did not enter the table** (ground truth: local JDK 17; this library: ICU 70):

| Question | Java | This library |
|---|---|---|
| `UTF-32` encodes `a\u0666` | `0000006100000666` (big-endian, no BOM) | `fffe00006100000066060000` (little-endian + BOM) |
| `UTF-32BE` decodes `0000feff0000006100000666` | `a\u0666` (swallows its own BOM) | `\ufeffa\u0666` (hands the BOM out as U+FEFF) |
| `UTF-32LE` decodes `fffe00006100000066060000` | `a\u0666` | `\ufeffa\u0666` |
| `x-UTF-16LE-BOM` decodes `feff61006606` | `\u6100\u6606` (swallows the other side's BOM, then reads little-endian) | `\ufffda\u0666` (hands out one replacement character, then reads little-endian) |
| `X-UTF-32BE-BOM` / `X-UTF-32LE-BOM` | exist (encoding carries a BOM) | do not exist (`forName` answers `UnsupportedCharsetException`) |

The root of those three `UTF-32` lines is the same thing: charsets in this library all go through ICU (the same as Android 8.0),
while Java's UTF-32 is written by `java.nio.charset.UTF_32*` itself as four-byte code points. Matching line by line would mean implementing these
four classes the way Java does. That is a different piece of work, and it is not stuffed into this batch.

### 6.107 A window of a window: the thickest block inside `TreeMapExtendTest` (2026-10-30, 1583 lines)

`testTreeMap` 43 → **45 tests** (44 is this table, 45 is B138, found afterwards). What this batch faced is harmony's `TreeMapExtendTest` (**154 methods**,
the largest block in the §4 tier "no test class of the same name" that is **fully implemented and can take the Android source as ground truth**),
and jsr166's `TreeSubMapTest` (63) / `TreeSubSetTest` (64).

**First, those one hundred and fifty-four methods grouped by what they ask** (counted from the name prefix):

| Prefix | Method count | What it asks |
|---|---:|---|
| `AscendingSubMapKeySet*` | 23 | key set of an ascending window: walk, find, cut, take away |
| `DescendingSubMapEntrySet*` | 22 | entry set of a descending window: contains / remove / walk |
| `SubMap*` | 20 | the window itself |
| `DescendingSubMapKeySet*` | 20 | key set of a descending window |
| `AscendingSubMapEntrySet*` | 18 | entry set of an ascending window |
| `DescendingSubMap*` | 13 | a descending window |
| `AscendingSubMap*` | 7 | an ascending window |
| `TreeMap*` | 6 | the whole map (construct, clear, clone) |
| `SubMapKeySet*` / `SubMapEntrySet*` | 6 + 6 | the window's two views |
| the rest | 13 | three iterators, `lower`/`contains`/`headMap`, clone and readObject |

**How far the existing 43 tests reach**: the side of the whole map (`TestThePairsNextToAKeyAreAskedFor`,
`TestTheMapIsWalkedDownAsWellAsUp`, `TestASubMapIsThePairsOfTheRangeItIsGiven`…) and
the 9542-line table from §6.35 are all there; **"a window of a window" has only two assertions**
(`TestBounds*SubrangeOf*Range`, which only ask "can it be cut into?"), whereas the seventy-odd methods above ask **after one more cut
on a window**, question by question. This is not "a few corners missing". It is a blank of that whole tier.

**The oracle**: Android's `java/util/TreeMap.java` together with `AbstractMap` / `AbstractSet` /
`AbstractCollection`, package names changed (`and15.java.util`), compiled together — **it has to be the Android copy
and not the desktop JDK**, because the stretch `BEGIN Android-changed:
Fix for edge cases` inside `AscendingSubMap.headMap/tailMap` is exactly what this batch pins. The probe is already in the repository:
`test/libcore/probes/util/treemap/TN147.java` (the file header says how to put it together) → **1583 lines**.

**Three things added to that script interpreter** (all in `test/libcore/como/util/treemap/main.cpp`):

| Added | Meaning |
|---|---|
| step `mkv:hm/tm/sm/dm` | cut once more from the **current window** (`mk:` still cuts from the whole map) |
| step `do:…` | in one line, make one change first, then ask what it looks like afterwards (before, a change could only be placed inside the question) |
| step/question `vrm:` | `values().remove(v)`, used to ask whether "take it out of the window by value" touches anything outside the window |

About twenty questions added on that side: `allhas`/`allrm` (values), `kshas`/`ksrm` (keySet),
`eshas`/`esrm` (entrySet, one pair of key and value compared), `nks` (navigableKeySet), `nkshead`/`nkstail`/`nkssub`
(cut the key set once more, including the form that excludes an endpoint), `nksfirst`/`nkslast`/`nkslower`/`nksfloor`/`nksceiling`/
`nkshigher`/`nkspfirst`/`nksplast` (the six neighbors of the key set, and taking one away), `nksdit` (walk descending),
`nksdesc` (the descending set), `nkstoa` (hand out an array), `nkscmp` (comparator), `kshash`/`eshar` (hashes of the two views).

**1583 lines identical, line by line** (after the two defects were fixed). A few Java facts pinned along the way:

- **Cutting once outside the window is not "clamped"; it is refused**: `subMap(3,8).headMap(2)` and `headMap(9)` are both
  `IllegalArgumentException`; **the only combination allowed is "the endpoint itself + excluded on both sides"**
  (`subMap(3,false,8,false).headMap(8,false)` answers `[3..7]`, while `headMap(8,true)` is refused) —
  that Android `Android-changed` stretch was added for this combination, and the desktop JDK is the same;
- **the direction of a descending window is reversed**: `subMap(3,8).descendingMap().headMap(6)` is `{7}` (in descending order, before 6
  there is only 7), and `tailMap(6)` is `{5,4,3}`; descending again returns to ascending;
- `first/last/lower/floor/ceiling/higher` on the key set compute **the window's endpoints**, not the whole map's;
- `values().remove(v)` through a window touches only the pair inside the window (`subMap(3,8).values().remove(101)`
  answers false, and the whole map is missing nothing);
- `navigableKeySet().comparator()` is **null** on natural order; on a descending window it is a
  `ReverseComparator` **object**, and `toString` carries an identity hash — this question cannot enter the table (two runs differ);
- hashes of the same map: the key set of `{3,4,5}` is `12`, the entry set is `316` (`3^103 + 4^104 + 5^105`);
  **and it wraps at 32 bits**: the key set of `{2000000000, 1000000000}` is **`-1294967296`**
  (`AbstractSet::GetHashCode` already accumulates as `unsigned int` and then widens; this one now has a criterion).

**Two real defects (both fixed; the criteria are in this table)**:

1. **B136: cutting the window's key set once more → the whole process segfaults**. `TreeMap::KeySet`'s
   `SubSet`/`HeadSet`/`TailSet` (three with 4 parameters and three with 2 parameters, six sites in all) **discarded**
   the answer of `mMap->SubMap/HeadMap/TailMap(...)`, then immediately `new KeySet(submap, true)`;
   when refused, `submap` is nullptr, and every later question on the key set dereferences a null pointer. **Before-change check**: the first line of this table
   (asking `navigableKeySet().headSet(8,true)` on `subMap(3,false,8,false)`) is a `Segmentation
   fault` on the spot (rc=139, no gtest summary line). After the fix, 1583/1583. All six sites changed to `FAIL_RETURN`
   — the same thing was **already right** at `TreeSet::SubSet/HeadSet/TailSet` and at the three sites in `Collections::UnmodifiableSortedMap`.
   Found again by "the library disagrees with itself".
2. **B137: `keySet().remove(null)` answered `false` instead of refusing**. `KeySet::Remove` discarded
   the answer of `IMap::Remove` and computed "was it deleted" from the size difference before and after the delete, so a null key that cannot be asked on natural order
   was answered as "there is no such key". Changed to `FAIL_RETURN`. **Before-change check**: the two lines `vksrm:~` and `ksrm:~`
   report `expected=!NullPointerException got=false`, and the other 1575 lines stay as they were.

**5 mutation groups** (`/home/xilong/tmp/mut_tn147.py`): change `mkv` to cut from the whole map → **629 lines** red;
drop `&& !inclusive` from the boundary exception of `HeadMap` → 5 lines red; the same site in `TailMap` → 2 lines red;
drop `FAIL_RETURN` from `KeySet::HeadSet` → **segmentation fault** (rc=139);
change `KeySet::PollFirst` to take the last one → 5 lines red. **No equivalent mutation.**

**A third defect (B138, a segmentation fault reachable with the default argument)**: `TreeMap::EntrySet::Remove`, on the
"this pair is not in the map" branch, wrote both `*contained = false;` and `return NOERROR;`
inside `if (nullptr != contained)` — and `contained` is `[out] Boolean* contained = nullptr`,
so **not asking for the answer is exactly the default use**. Execution then falls out of the block and continues with `p->GetValue(pv)`, and `p` is the null just tested:
`entrySet().remove(new SimpleEntry<>(a key that is not in the map, a value))` without asking for that boolean, and the whole process dies on the spot.
Criterion `TakingOutPairsNobodyAsksAboutLeavesTheMapAsItWas` (44 → **45 tests**): key not in the map, value wrong,
not a pair at all, and `nullptr`, four kinds, and each time the answer is not asked. **Before-change check**: that test, at the "key not in the map" step,
`Segmentation fault` (rc=139); after the fix, 45/45. `NavigableSubMap::EntrySetView::Remove` in the same file
is **right** (the return is inside that level's braces) — "the library disagrees with itself" again.

This round did **not** add a null check to all three things indiscriminately. The reasons are recorded separately, so a later reader does not add them by imitation:

| Question | Conclusion |
|---|---|
| Should `obj` (the key) be checked for null first | **No**. Java's `KeySet.remove` is exactly `int oldSize = size(); m.remove(o); return size() != oldSize;`. Whether a null key should be refused is said by **the map's comparator**: natural order answers `NullPointerException`, and a map with a comparator allows a null key. Writing `if (nullptr == obj)` at this layer would refuse the latter too, the opposite of Android's behavior (the two lines `ksrm:~` / `vksrm:~` in the ground-truth table pin the natural-order half). |
| Should `contained` be checked for null | **It already is**, and it must be: `[out] Boolean* contained = nullptr` means "the caller may decline this answer". What actually had to be fixed is not the null check, but **after the null check, the `return` must not be saved away inside it too** (that is what B138 is). |
| Should `IMap::Probe(mMap)` be checked for null | **It cannot be told apart, and it does not need to be**: `mMap` is `INavigableMap*`. The two construction sites are `new KeySet(this, false)` in `TreeMap::NavigableKeySet` and `new KeySet(submap, true)` for a window, and neither is empty (the latter's `submap` at these two generation sites has already been changed to `FAIL_RETURN`; see B136). And `AbstractMap` does implement `IMap`. `TreeMap` and `NavigableSubMap` both come down from it, so `Probe` always succeeds. If a defense is really wanted, the right place is **at construction** (both sites are already after `FAIL_RETURN`), not on every call. |

**A whole-library search for the same shape** (this question is worth recording; the method is more useful than the conclusion): the pattern "inside `if (nullptr == X) {` there is
**only** a `return` nested in `if (nullptr != Y)`, and outside the block `X` is still dereferenced" was scanned through
`libcore/src`. In the same family there are 23 other sites of "optional out-parameter + early return" (`TreeMap::Remove`, `AbstractMap::PutIfAbsent`,
`Hashtable::Put`, `ArrayDeque::RemoveFirst/Last`, `LinkedList::Remove*Occurrence`,
`ConcurrentHashMap::EntrySetView::Remove/Add`, `ConcurrentLinkedQueue::AddAll`,
`TreeMap::NavigableSubMap::EntrySetView::Remove`, and so on). **The return is inside that level's braces** at every one of them. There is no second site
that falls onto a null. In the same round, two **uninitialized** `Integer`s and two discarded
`GetSize`s inside `KeySet::Remove` were closed off (`Integer oldSize = 0; FAIL_RETURN(GetSize(oldSize));`) — today's `GetSize`
cannot fail, but "computing an answer from a variable nobody has written" is the same fault as B138.

**What is still not migrated in this tier, and why** (not an omission):

- `test_SubMap_readObject` / `test_TreeMap_readObject`: serialization. COMO does not go through `Serializable`;
- `toArray(T[])` (fill an array the caller provides): `ICollection::ToArray` always allocates a new one. There is no such overload;
- `containsAll`/`removeAll`/`retainAll` on `EntrySet`: that is `AbstractCollection`'s implementation,
  already guarded by the tables in `testCollections` / `testAbstractQueue`. This window layer is only "walk entrySet";
- a map with a comparator (`TreeMapTest.MockComparator`): `CTreeMap`'s comparator constructor and
  `IComparator` exist, but **this batch did not ask them** (the difference between natural order and comparator order on window bounds needs a tier of its own) —
  recorded here as the entry for the next batch;
- `clone`: `TestClone` / `TestTheCloneIsAMapOfItsOwn` already cover it, and clone does not produce a new kind of question.

### 6.106 `StringStatic::Class`### 6.106 `StringStatic::Class`: the last batch of `String2Test`, "implemented, only the entry is missing" (2026-10-29)

Eleven methods in `String2Test` still could not be hung on, because **there is no static entry**: the nine overloads of `valueOf` and
the two of `copyValueOf` are all static members of `String` in Java, while `IString` on this side has only instance methods
(`valueOf(Char)` / `valueOf(char[])` / `valueOf(char[],int,int)` exist in the C++ `String`,
the other six are in `StringUtils`, and `valueOf(Object)` is in `Object::ToString` — **not one implementation is missing**).

**The approach**: following the shape of `CharacterClass.cdl`, open a new `StringClass.cdl`, `namespace StringStatic {
interface Class }`, served together by `coclass CString` (`interface como::core::StringStatic::Class;`
+ `public StringStatic::Class` + `COMO_INTERFACE_IMPL_4` → `_5`). All eleven members only forward:

| Member | Forwards to | Java's answer (pinned in the test) |
|---|---|---|
| `ValueOf(Boolean)` | `StringUtils::ToString` | `"true"` / `"false"` |
| `ValueOf(Char)` | `String::ValueOf` | one character in, one character out (**65534 of the basic plane, asked one by one**) |
| `ValueOf(Array<Char>)` | `String::ValueOf` | `"World"` |
| `ValueOf(Array<Char>, Integer, Integer)` | `String::ValueOf` | `"World"`; out of range answers `E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION` |
| `ValueOf(Double)` | `StringUtils::ToString` | `"1.7976931348623157E308"` |
| `ValueOf(Float)` | `StringUtils::ToString` | `"1.0"`, `"0.9"`, `"109.567"` |
| `ValueOf(Integer)` | `StringUtils::ToString` | `"1"`, `"-2147483648"` |
| `ValueOf(Long)` | `StringUtils::ToString` | `"927654321098"` |
| `ValueOf(IInterface*)` | `Object::ToString` | the object's text; `null` → `"null"` |
| `CopyValueOf(Array<Char>)` / `(…, Integer, Integer)` | same as `ValueOf` | `"HelloWorld"` / `"World"` |

Criterion: `testCString` **19 → 20 tests**. The values are Java's (the original text of those stretches of harmony `test_valueOf*` / `test_copyValueOf*`).
**7 mutation groups, all turned red**: `valueOf(boolean)` answers the opposite, `valueOf(Integer)` prints hexadecimal,
`valueOf(Char)` goes through the C-string constructor, the range check is removed, `valueOf(Object)` answers empty, `valueOf(Double)` prints as
float, and **the NUL fix in `valueOf(char)` is rolled back** (see below).

**A real defect hit while adding the tests (B134)**: `String::ValueOf(Char)` first writes into `char buf[5]` and then builds with
`String(buf)` — that constructor is by **C string**, and it stops at the first NUL, so
`valueOf('\u0000')` answers **empty text** (length 0; Java is 1). Changed to `FromBytes(buf, byteSize)`,
the same root as B132, "a C string is not a text". The criterion is that loop of 65534 above — it goes red on the spot at
0.

**The surrogate half is not fixed; it is pinned (B133)**: `valueOf((char)0xD800)` answers empty text, because an unpaired surrogate has
no spelling in UTF-8 (the unit on this side is a code point; Java's is a UTF-16 code unit). The test writes it down and the comment points at
B133. Changing it will be noticed.

**One build pitfall (recorded; the cost was not small)**: this batch added a **new interface header**
(`como.core.StringStatic.Class.h`), so the `como.*.h` generated by cdlc in the test directories have to be cleared and regenerated.
But `find test -name "como.*.h" -delete` also deletes **the test's own component headers** (`como.test.IBar.h`,
`como.demo.IFoo.h`, and those), and those `add_custom_command`s **have no `DEPENDS`** —
as long as the OUTPUT is still there they never rerun. After the headers are deleted the whole tree fails to build (12 `fatal error: … No such file`).
Two correct approaches: delete only the OUTPUT (`_como_*.cpp`, `*Pub.cpp`, `MetadataWrapper.cpp`),
or rerun the 220 cdlc commands in `build.make`. This round was the latter (`grep -rh "tools/x64/cdlc"
test --include=build.make`, then execute them one by one). Noted along the way: **clearing generated files means clearing "outputs", not clearing "byproducts"**.

### 6.105 The array side: `ToCharArray` and the two constructors that "build from a character array" (2026-10-29)

Another group of methods in `String2Test` still could not be hung on, because this side **has no corresponding entry**, not because there is no implementation:
`test_toCharArray` wants `toCharArray()`, and `test_Constructor$CII`/`test_copyValueOf` want
`String(char[])` and `String(char[], int, int)`. This batch adds the three entries (all pure forwards;
`String` has long had `GetChars()` and `String(const Array<Char>&, Integer, Integer)`):

| Added | Java counterpart | Semantics |
|---|---|---|
| `IString::ToCharArray([out] Array<Char>&)` | `toCharArray()` | a character array; one code point outside the basic plane is still one element |
| `Constructor(Array<Char>)` of `coclass CString` | `String(char[])` | — |
| `Constructor(Array<Char>, Integer, Integer)` of `coclass CString` | `String(char[], int, int)` | **out of range answers `E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION`** (Java is not lenient either) |

**Criterion**: `testCString` **18 → 19 tests** (`ATextMadeOutOfAnArrayAndAskedForItsCharsBack`):
build from the whole array, build with a start and a count, three kinds of out-of-range (negative start, start plus count past the end, negative count),
and the element counts of `ToCharArray` on five texts (including `中文` and `a😀b`) and the value of each element.
**3 mutation groups, all turned red**: `ToCharArray` omits the first character, building from an array omits the last character,
and the range check is removed for the whole stretch.

**This round stepped on another pitfall of the test itself (recorded)**: `\xadb` inside `"a\xe4\xb8\xadb"` is taken as
**one** hexadecimal escape (`\x` eats every following hexadecimal digit), so the text is not the three characters that were intended,
and what shows up is "`ToCharArray` is short by one" — which looks like an implementation error. Changed to `"a\xe4\xb8\xad" "b"`,
two adjacent literals. The lesson: **when a hexadecimal escape is immediately followed by an ASCII letter, the literal must be broken**.

**Still cannot be hung on (the reason is updated in §7 item 14)**: four `getBytes` (they want the charset layer,
and `CCharset` is not a coclass), `getChars(int,int,char[],int)` (it wants an array **provided by the caller**;
array parameters on this side are `[out]` or `[in]`, and there is no `[in, out]` array), `intern`
(a JVM concept; String on this side is a reference-counted value object), `format` (in the Formatter family),
eight `valueOf` and `copyValueOf` (they want a `StringClass` static interface, which this side did not have yet;
the content of `test_copyValueOf` is in fact covered by the two constructors above).

### 6.104 `compareTo` and `hashCode` changed to Java's numbers (2026-10-29)

**Background**: `IString::CompareTo` had only ever promised the **sign** — the implementation goes through `String::Compare`,
which is a `memcmp` byte difference plus a length difference of ±1. Java's `compareTo` answers
**the difference of the first two UTF-16 code units that differ**, and when they are equal it answers **the difference of the code-unit counts**; `GetHashCode` goes through
`String::GetHashCode` (a hash of the bytes). Java's is `h = 31 * h + code unit`, wrapping at 32 bits.
Both were "the order is right, the number is not".

**Why it can be changed now**: both of Java's questions depend only on **code units**, and code units can be computed from code points
(one code point outside the basic plane = a surrogate pair). So `CString` gained a `CodeUnitsOf`:
turn the text into a UTF-16 code-unit array by code point, and both `CompareTo` and `GetHashCode` compute on that.
The multiplication in `GetHashCode` is done **unsigned** (signed multiplication overflow is undefined in C++, while Java's answer
is the value after it wraps), and the result is handed out as a 32-bit signed value.

**Criterion**: probe `test/libcore/probes/core/string/HC146.java` — **16 hashCode lines**
and **256 compareTo lines** between each pair of these 16 texts. Four of the texts are outside the basic plane
(`😀`, `a😀b`, and so on), and there are also `ß` and `İ`. It entered `testCString` (**17 → 18 tests**).
**3 mutation groups, all turned red**: hash computed by code point, order computed by code point, order answering only the sign.

**One thing looked up and filed along the way (B133)**: the comment on `GetLength` says "UTF-16 code units",
but the implementation counts **code points** — outside the basic plane each character is off by one (`"😀".length()` Java answers 2, this side answers 1),
and the indices of `charAt`/`substring` are code points too. Changing it means swapping `String`'s whole index scheme over to code units,
a refactoring that runs through the whole library. This round **did not do it** (the task said not to do an unrelated large refactoring). Filed as B133;
`compareTo`/`hashCode` already go around it with their own `CodeUnitsOf`.

### 6.103 B131 closed: one character becoming two characters in case mapping (2026-10-29)

**Why this is not "change a parameter of `u_toupper`"**: Java's `String.toUpperCase` is not
`Character.toUpperCase` applied character by character. In Unicode's SpecialCasing, about a hundred code points
answer with **text** (`ß`→`SS`, `ﬁ`→`FI`), one answers with a **decomposition** (`İ`→`i`+U+0307),
and one more depends on context (a Greek capital sigma is `ς` at the end of a word and `σ` elsewhere) — this last one
is not a function of a single code point at all.

**Where the table comes from**: not copied by hand. The probe `test/libcore/probes/core/string/SC145.java` asks
every code point from `U+0000..U+10FFFF` (skipping the surrogate range) and prints only those for which "`String`'s answer differs from the simple mapping",
**103 lines** (102 uppercase, 1 lowercase). Each line gives Java's complete answer (neither half omitted).
In C++ it is a table of `{ code point, uppercase bytes, lowercase bytes }`, searched by binary search.

**Implementation**: `ToUpperCase`/`ToLowerCase` changed from "edit in place by bytes" to "rebuild character by character" —
editing in place holds only when "one character replaces one character, and the length does not change". It does not hold for `ß`→`SS`.
Final_Sigma follows SpecialCasing's own words: looking backward through case-ignorable characters must hit a cased one,
and looking forward through them must not hit another cased one.

**Criterion**: `testCString` **15 → 17 tests** (the 103 lines ask both the upper and the lower side; plus five sigma contexts:
alone, end of word, start of word, middle of word, two in a row). `WhatCaseBeyondAsciiAnswers` in `testRuntimeString`
changed from "write the difference down" to asserting Java's answer.
**4 mutation groups, all turned red**: uppercase ignores the table, lowercase ignores the table, sigma is never the word-final form, and the word-final direction is reversed.

**A pitfall stepped on while rewriting (recorded)**: the first rebuild used `text += buf` (a C string),
so **a character whose code point is 0 was dropped** — the existing test `ATextWithANulInItIsATextLikeAnyOther`
caught it on the spot (it was written for the NUL work in that §5.x batch). Changed to `FromBytes(buf, size)`, handing it over with a length.
The lesson: **when rebuilding character by character, "one character" is not "one C string"**. NUL is a legal character.

**One place that still differs (written into B131)**: case-ignorable recognizes only the apostrophe, the soft hyphen, a few punctuation marks, and
U+0300–U+036F. The full derived property was not brought over.

### 6.102 `IString` grew from 5 methods to 22: moving `String2Test`'s assertions back onto the coclass side (2026-10-29)

**Why this batch**: `String2Test` has 65 methods, while COMO's `IString` has only 5
(`CompareTo` / `GetCharAt` / `GetLength` / `SubSequence` / `ToString`) — those 65 methods
**have nowhere to hang**. The C++ `String` has long had a large half of them, and B130 already aligned the search family's semantics with Java.
What was missing was only "exposing it".

**What was added (17, all appended at the end of the interface; not one existing method index moves)**:

| Member | Java counterpart | What to watch in the semantics |
|---|---|---|
| `IndexOf(Char, Integer)` / `IndexOf(String, Integer)` | `indexOf(int, int)` / `indexOf(String, int)` | a negative start is read as the start; a null answers `min(from, length)` (B130's semantics) |
| `LastIndexOf(Char, Integer)` / `LastIndexOf(String, Integer)` | same names | a negative start answers -1 (there is no "before the start" to search back into) |
| `StartsWith(String, Integer)` / `EndsWith` / `Contains` | same names | a position `< 0` or `> length - prefixLength` answers false; a null is a prefix everywhere on `[0, length]` |
| `IsEmpty` | `isEmpty()` | — |
| `Trim` / `ToLowerCase` / `ToUpperCase` | same names | trim removes code points ≤ 0x20 (not "whitespace"); case follows the code-point mapping (the SpecialCasing difference recorded in B131 is still there) |
| `Replace(Char, Char)` / `Replace(String, String)` | `replace(char,char)` / `replace(CharSequence,CharSequence)` | see B132: **an empty target must be inserted once at every character boundary** |
| `Substring(Integer)` / `Substring(Integer, Integer)` | `substring(...)` | **out of range answers `E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION`**, an intentional fork from the C++ `String::Substring` "clamp" (the reason is recorded at the end of B132) |
| `EqualsIgnoreCase` / `CompareIgnoreCase` | same names | only the sign is promised (Java answers the difference; this side answers a byte difference; see the same-family note in B130) |

**The second batch (the same day)**: `RegionMatches` / `RegionMatchesIgnoreCase`, two of them (Java's
`regionMatches` and `regionMatches(true, …)`). The C++ `String` has long implemented both questions,
and the rules match Java (a negative position, a position past "length minus count", and a negative count all answer false),
so they are pure forwards. The criterion is **8000 lines** added from the same oracle machine (8 texts × 5 texts × 5 positions ×
4 positions × 5 counts, including out of range and negative counts), entering the second test of `testCString`.
2 mutation groups: drop the "not enough left at both ends" check, and change the ignore-case one into an exact comparison — both turned red.

**Criterion**: oracle `test/libcore/probes/core/string/ST144.java`, **3969 lines** (12 texts ×
15 needles × 4 positions + `substring` at every index; the out-of-range line is written `!`). Fields are uniformly
`#<hexadecimal bytes>` or decimal, and **not one place was checked by eye**. The table entered
`testCString` (**13 → 15 tests**: two tests, one runs 3969 lines, one runs 8000 lines,
and one red line does not block the ones after it).

**The thing most worth recording in this round: the oracle itself wrote one line wrong, and the implementation was right.**
The first version of the probe pasted the answer of `lastIndexOf(c)` (without a position) onto the line `arg2 = 0`,
so the line `"ab".lastIndexOf('b', 0)` said Java answers **1** (the true value is **-1**) —
what came out looked like "the implementation is wrong". Asking Java directly with `/tmp/J.java` showed it was the table that was wrong:
`lastIndexOf(c)` **is not equal to** `lastIndexOf(c, 0)`. The fix was to delete those two lines (position 0 is walked by the
position-carrying lines in the loop), **and** to write this difference clearly in the probe. The lesson: **the table has to be checked too**. The way to check is to take
two or three lines and ask Java once. "The probe printed it" is not enough to treat it as right.

**6 mutation groups, all turned red**: `IndexOf(String)` ignores the position, `LastIndexOf(Char)` ignores the position,
`StartsWith` widens the bound, `Substring` lets one position past the end through, empty-target `Replace` falls back to "leave it as it is",
and `Trim` removes only the left end.

**A regression added on the C++ side along the way**: `testRuntimeString` 19 → **20 tests**
(`StringSearch.ReplacingARunOfText`: ten situations of `replace`, including a null and multibyte characters),
because it guards the same `ReplaceInternal`.

### 6.101 `toString` of four atomic classes (2026-10-28)

In Java these three array classes and `AtomicReference` all override `toString`. On this side none of the four does —
they go through the `IObject` one (the object's own representation). Java's text is:

```
new AtomicIntegerArray(new int[]{1,2,3})        -> "[1, 2, 3]"      the empty one -> "[]"
new AtomicLongArray(new long[]{4,5})            -> "[4, 5]"
new AtomicReferenceArray<>(new Integer[]{6,7})  -> "[6, 7]"         null -> "null"
new AtomicReference<>("hi")                     -> "hi"             null -> "null"
```

Three points of care in the writing:

- **the two numeric arrays** join `", "` the way `Arrays.toString` does. Elements are `StringUtils::ToString`,
  so both ends of the type are written in full (`-9223372036854775808`);
- elements of **the reference array** are handed to `Object::ToString(IInterface*)` (it itself writes "there is none" as
  `null`), and **the element is copied under the lock before joining** — every access of this class is under `mMutex`.
  Joining while letting someone else change the same element is a form this layer never had;
- `AtomicReference` is also `Object::ToString(get())`, so holding an `Integer` prints `42`,
  and holding some other coclass prints that coclass's own text.

**`AtomicMarkableReference`/`AtomicStampedReference` do not override in Java** (what prints is
something like `AtomicMarkableReference@18b4aac2`), so those two **must not be touched** — this is written here
because "who in the family overrode, and who did not" can only be checked one by one. It cannot be inferred from the family.

Criterion: each of the four binaries +1 test (`testAtomicIntegerArray` 8 → 9, `testAtomicLongArray` 8 → 9,
`testAtomicReferenceArray` 7 → 8, `testAtomicReference` 8 → 9). The text is compared line by line against the table above,
and the empty one and the one containing `null` are both in it. **4 mutation groups, all turned red**: drop the space after the comma,
print a long integer as 32 bits, replace the brackets with braces, and print "there is none" as an empty string.

**One pitfall on the test side**: what `String::ValueOf("a")` hands back is a `String`, not a boxed interface pointer;
each directory's own `NewIntegerObject`/`NewNumber` is the one that boxes the value into `CInteger`.
(This is the same thing as the note in §6.34 that `String::ValueOf` accepts only `Char`/`Array<Char>`.)

### 6.100 The "it is also a Number" side of the two adders (2026-10-28)

`java.util.concurrent.atomic.LongAdder` and `DoubleAdder` **both extend Number** in Java,
so besides `sum()` they also promise six things (`intValue`/`longValue`/`floatValue`/`doubleValue`/
`byteValue`/`shortValue`) and a `toString` (the sum written out). On this side:

- `CLongAdder` serves only `ILongAdder`. Not one of the six exists, and `toString` goes through the `IObject` one
  (the answer is the object's address);
- `CDoubleAdder` is the same.

That is, **a whole side of the contract is missing**, not "the implementation was written wrong". The change follows the `CInteger` set:
add one line `interface INumber;` in the cdl coclass body, the class additionally inherits `public INumber`,
change `COMO_INTERFACE_IMPL_1` to `_2`, then add the six and `ToString`.

**Two places here are not finished by "just convert". Both are Java's semantics:**

1. `DoubleAdder`'s `intValue()` is Java's **narrowing from double to integer**: truncate toward zero,
   **if it does not fit, answer the two ends of the type** (not the wrap of a C conversion), and NaN answers 0; `byteValue()`/`shortValue()`
   **narrow that int again**. So `byteValue` of `300.0` is **44** (300, not 127),
   `byteValue` of `1.0E10` is **-1** (2147483647 narrowed, not 1e10), and of `-1.0E10` it is 0.
   **C's `(int)` on a double that does not fit is undefined behavior. Neither can be used directly.** Two new file-local
   statics were added: `IntegerOfADouble` (saturate + NaN→0) and `LongOfADouble`.
2. `LongAdder`'s `intValue()` **truncates to the low 32 bits**: `2^32` answers **0**, `Long.MAX_VALUE` answers **-1**.
   The direction is the opposite of the one above, so the two classes cannot share one narrowing.

`toString`: `LongAdder` uses `StringUtils::ToString(Long)`, `DoubleAdder` uses
`StringUtils::ToString(Double)` (that is `Double.toString`, so `0.0`, `1.5`, `2.147483648E9`,
`Infinity`, and `NaN` all match).

**Criterion**: `testLongAdder` **6 → 7 tests**, `testDoubleAdder` **5 → 6 tests**, one table each.
The values are what Java printed (probes `LV144`, `DA2`, `DB`). The two floating-point lines are compared **bitwise**.

**5 mutation groups, all turned red**: `LongAdder`'s integer changed to saturate, `LongAdder::ToString` prints the narrowed one,
`DoubleAdder`'s `intValue` changed back to a C conversion (wrap), `DoubleAdder`'s `longValue` changed back to a C conversion,
and `DoubleAdder::ToString` prints the narrowed one.

**Two pitfalls of the tests themselves (recorded)**:

- **`0.0 / 0.0` in C++ is a "negative NaN" (`0xFFF8000000000000`), while `Double.NaN` is positive**
  (`0x7FF8000000000000`) — a bitwise comparison goes red, and the red is "the table is wrong". Use `NAN` from `<cmath>`.
- `ILongAdder` **has no** `ToString` (it is on `IObject`), so it has to be asked with
  `IObject::Probe(adder)->ToString(text)`; the six of `INumber` can be asked via `INumber::Probe` only because they were added to the coclass's
  interface table this time — before the change, Probe came out empty.
### 6.99 22 runs of `AtomicBoolean` (2026-10-28)

This small class has only six methods (`Get` / `GetAndSet` / `Set` / `LzaySet` / `CompareAndSet` /
`WeakCompareAndSet`). The existing 11 tests are handwritten and ask, one by one, "after it is set, is what is read that value".
**Nowhere do they ask "what was left when it was not changed"** — and that is exactly the side these six methods are easiest to get wrong:
when the expected value of compare-and-set is not there, **it must not change**; `Set` **always** changes; `GetAndSet` answers the value **before the change**.

Criterion: oracle `test/libcore/probes/util/concurrent/atomic/atomicboolean/AB143.java`,
**22 runs** (each is "initial value; step; step…", the steps are `g`/`q:V`/`s:V`/`l:V`/`c:A,B`/`w:A,B`,
and `get` is asked once more at the end). **The answer of every step** of every run is compared in order. `testAtomicBoolean`
**11 → 12 tests** (one test, 22 lines, EXPECT line by line; one red line does not block the ones after it).
**22 runs identical, line by line. No defect caught.**

**One contract difference that has to be written clearly (not a defect, but it changes with the machine)**: the Java documentation says
`weakCompareAndSet` **may** answer false, and change nothing, even when the expected value is there. In these 22 runs
the ground truth of the eight `w:` sites is all "the same answer as `compareAndSet`", because this machine's
`CompareExchangeWeakRelaxed` does not spuriously fail under a single thread. **So these lines pin "on this machine",
not the contract**: if a later machine can fail spuriously, those lines have to be relaxed to the contract (answering false and not changing is also accepted).
They must not be turned around and treated as the implementation being broken. This is written into the test's comment.

**4 mutation groups, all turned red**: `Set` spins doing nothing, `LzaySet` spins doing nothing, `GetAndSet` answers the new value instead of the old value,
and `CompareAndSet` writes unconditionally without looking at the expected value.

**Lesson**: a small class is worth a table too, but the weight of the table has to sit on **the side it is easiest to get wrong**
(here, "what was left when it was not changed"), not on asking each of the six methods once and calling that done.

### 6.98 The family left of `java.lang.Math`: the two `scalb`s (2026-10-28)

After the previous batch filled in `nextUp/nextDown/nextAfter`, the public static members of `java.lang.Math` were checked one by one.
**Only one place had an implementation and no public face**: `scalb`. Of the two overloads, `Math::Scalb(Double, Integer)` had long been written
the Java way (`libcore/src/como/core/Math.cpp`; Formatter uses it). `scalb(float, int)` simply did not exist.
What remains of the public statics in Java 8 is the "exact arithmetic" family (`addExact`/`multiplyExact`/`toIntExact`, and so on).
That family is **deliberately not taken in**. The reason is written in `MathClass.cdl` (integer overflow in this library follows C++ semantics, and a separate
exception-throwing arithmetic is not set up). So `scalb` is the last hole.

**Why it is worth a question of its own, and not only "just expose it".** Java writes both of these in Java rather than handing them to the platform:

- first **clamp** the scale factor — the double one clamps to ±2099 (`MAX_EXPONENT + -MIN_EXPONENT +
  SIGNIFICAND_WIDTH + 1`), the float one clamps to ±278;
- the clamp is done **in two stretches** (first multiply by `2^(scale % 512)`, then multiply stretch by stretch by `2^±512`), so shrinking rounds at most once;
- the float one **computes in double and then narrows**, so "the only rounding" is that narrowing.

Not one of these three can be reverse-engineered out of `ldexp` (`ldexp`'s scale factor is not clamped), so the semantics are copied
rather than swapped for a libm call.

**The change** (three sites, all small):

- append `Scalb(Double, Integer)` and `Scalb(Float, Integer)` at the end of `MathClass.cdl` (existing indices do not move);
- `Math::Scalb(Float, Integer)` is new in `Math.cpp`: clamp to ±278, then
  `(Float)((Double)f * PowerOfTwoD(scaleFactor))`;
- two forwards in `CMath`.

**Criterion**: oracle `test/libcore/probes/core/math/SC143.java`, **644 lines**
(14 doubles × 23 scale factors = 322; 14 floats × 23 = 322). Every parameter and every answer is compared
**bitwise** — so the sign of zero and the payload of NaN are both in it. The scale factors picked are: 0, ±1, ±2,
the indices of the two-stretch clamp (512 / 513 and 149 / 150), both ends of the clamp and one step further out (±2099 / ±2100, ±278 / ±279),
and both ends of `Integer`. `testMath` **23 → 24 tests**. The metadata test's `OVERLOAD_NUMBER`
**62 → 64**, and the method table gains one line `{ "Scalb", 2 }`.

**644 lines identical, line by line. No defect caught** — this site (the double one) is the kind this library had long written the Java way and nobody had asked,
so the value of the criterion is "whoever later dares to change it to `ldexp` will be caught". See the last line of the mutation table below.

**4 mutation groups, three red and one green:**

| Mutation | Result |
|---|---|
| the double one's scale-factor upper bound changed to 512 | **red** (84 lines) — the `2100` family changes from `+inf` to a finite value |
| the float one's upper bound changed to 127 | **red** (84 lines) — `scalb(1.0f, 149)` changes from `+inf` to 1.7e38 |
| the float one changed to `f * (Float)PowerOfTwoD(n)` (multiply in float first) | **red** (41 lines) — it overflows / loses precision before the narrowing |
| the float one changed to `ldexpf(f, n)` | **green**, and it is **equivalent**: `ldexpf` itself is a single correctly rounded operation, and the double product on Java's path is **exact** (the scale factor is clamped to ±278, far inside the double exponent range), so both paths round only once, at the same point. What the JDK comment worries about as "two multiplications" is not `ldexpf`; it is a form such as `d *= 2^MIN_EXPONENT; d *= 2^(n % MIN_EXPONENT)` |

**Lesson**: looking up "Java has it, this side does not" must not compare class names only — this site is **the implementation was already there, and the interface did not expose it**.
`grep -n "^\w* Math::" libcore/src/como/core/Math.cpp` against `MathClass.cdl` brings it out.

### 6.97 This round: verify first, add three float neighbors, and hit an overflow (2026-10-28)

**One. Verify first. Code being there is not enough to treat it as right.**

- After a whole-tree build of the release tree, the full suite: **236 binaries / 234 passed / 0 failed / 2 skipped / 3523 tests**
  (before this batch's changes).
- **The aubsan tree was broken**: the whole-tree `make` had **10 compile errors**, all falling on
  `test/libcore/como/core/{class,method,constructor}/main.cpp` —
  "`IClass` has no `GetSignature`", "cannot convert `String` to
  `const Array<IClass*>&`". The cause is that the previous round added **asking for a method by signature**
  to the public `.cdl` (B122): the release tree had been rebuilt, while the `libcore.cpp` / `_cdlc_generated_all.{h,cpp}` / `como.*.h`
  generated by cdlc in the aubsan tree's test directories were still the old ones.
  Paired with the new `libcore.so`, that is an ABI mismatch. The fix follows the existing one:
  `find $OUT_PATH/test -name libcore.cpp -delete` (and with it the two `_cdlc_generated_all.*`)
  then a whole-tree `make -j16 -k`, **0 error**; then the whole tree was rebuilt once more and the full suite was run,
  **236 binaries / 234 passed / 0 failed / 2 skipped / 3530 tests**. This one is worth writing on its own,
  because a conclusion such as "the sanitizer tree is green" is entirely false when the tree has not been rebuilt.
- `cdlcDraftcodeOverAModuleThatNamesAnInterfaceItDoesNotHave` in `test/compiler`
  necessarily fails **without `source build/envsetup.sh` (`LIB_PATH` unset)**:
  `[ERROR] MetadataUtils : The file path is null or empty` →
  `Load metadata from comort failed` → cdlc answers 255. A/B passed: swapping
  `MathClass.cdl` back to the HEAD version fails the same way; with the environment in place,
  `[ 83%] Built target comort` + cdlc exits normally. **Not broken by some particular change. The environment was missing at build time.**

**Two. Added tests: three "float neighbors" of `java.lang.Math` did not exist here at all before.**

`java.lang.Math` has `nextUp(float)`, `nextDown(float)`, `nextAfter(float, double)`.
This side had none of the three (`Math::Scalb(double, int)` had long been implemented; it was just not exposed. Formatter uses it).
This batch adds them. The approach follows this library's existing "static methods hang on `MathStatic::Class`", **appended at the end of the interface**,
and not one existing method index moves:

| Member | Why this side cannot substitute the double one | Implementation |
|---|---|---|
| `NextUp(Float)` / `NextDown(Float)` | the neighbor of 1.0f is 1.0000001f, a difference no narrowing of a double back to float can produce; the neighbor of 1.0d is 2.2e-16, which float cannot even represent | `nextafterf`; zero answers ±`Float.MIN_VALUE` on its own |
| `NextAfter(Float, Double)` | the direction is a **double**. It can stand between two floats (`nextAfter(1.0f, 1.0)` answers 1.0f itself, and the answer is not "the next float") | when the two numbers are equal, answer the direction narrowed (so the sign of ±0 is kept); otherwise pick the direction of `nextafterf` by magnitude; NaN on either side answers NaN |

Oracle `test/libcore/probes/core/math/NF142.java` (16 + 16 lines). The table entered
`testMath` (**21 → 22 tests**). The metadata test's `OVERLOAD_NUMBER`
**59 → 62** (each of the three names gains one overload, 1 → 2). **32 lines identical, line by line. No defect caught**
(these sites were ported from the JDK's bit-operation form to begin with).

**Three. Mutations: two groups red, one found to be equivalent.**

1. Drop the `(Double)start == direction` branch inside `NextAfter(Float, Double)` →
   **3 lines red**, exactly `1.0f→1.0`, `+0→-0`, `-0→+0`;
2. `NextDown(Float)`'s zero answers `+Float.MIN_VALUE` → **2 lines red** (the two zeros);
3. drop the "a negative walks toward zero" branch inside `NextUp(Float)` (leave only `nextafterf(f, +∞)`) → **green**,
   and this is not the test being under-written: `nextafterf` of a negative toward `+∞` is already **walking toward zero**,
   which is the direction nextUp wants. The two branches were the same value to begin with. **An equivalent mutation, recorded here so it is not treated as a hole next time.**

**Three-bis. A real defect hit while adding the tests (it shows up only in the sanitizer).**

The newly added second test `TheWholeNumberDivisionsAtTheEdgesOfTheType` asks
`floorDiv` / `floorMod` at the edge of the type (`INT_MAX` and `LONG_MAX`, divisor `-2`; the least integer divided by `-1`).
The aubsan tree immediately reported **four signed overflows** (`r * y` and `x - q * y` in `Math.h`). The answers had always been right
(after two's-complement wrap they are exactly Java's answers), so no assertion can see it — already rewritten in the "remainder" form.
See §5.46 for the detail. `testMath` therefore **22 → 23 tests**. After the change the same test has only the `1 << 31` one left in `external/fdlibm`
(third-party code, pre-existing).

**Four. The progress page added this round.**

`docs/libcore/migration_status.md` is generated by `tools/libcore_migration_status.py`.
It answers "how many test methods each of the two Android trees has, how many tests COMO has, and which classes line up":

```
harmony-tests  642 .java files (584 *Test.java)  7596 test-method declarations  4768 distinct method names
jsr166-tests    93 .java files ( 91 *Test.java)  3408                              1391
COMO          153 test directories  181 test classes  2594 TEST(...)  142 classes with the same name as Android
full suite    236 binaries / 233 passed / 1 failed / 2 skipped / 3524 cases
```

"Lines up" only says this class has a local criterion. **It does not say what fraction is covered** — one COMO test often covers
two or three of Android's, while a large number of methods on the Android side have no corresponding API here. The remaining 533 classes that do not line up
are ranked by method count in section 4 of that page. The reason for each is still written in §7 of this file and in those two migration documents.

**The one failure in the full suite is a pre-existing flake, not something this batch brought**:
`ASocketThatAskedAndWasNeverAnsweredGivesEverythingBack` in `bug_hunting/zeromq`
reports, under the load of the whole suite, "eventfd went from 5 to 7, and the cap is +1". Run alone with `--gtest_filter='ZeroMQSocket.*'`
three times in a row, it is 2/2 passing. What it measures is the number of eventfds in the process. A socket another test is using at the same time
makes it count one extra — unrelated to `Math`, and unrelated to any line of this batch.

## 7. Reasons not yet migrated (by large category)

1. **Static methods not exposed (partly solved).** COMO's `IInteger`/`ILong`/`IByte`/
   `IShort` have only instance methods. The class-object interface originally had only `CreateObject`. This round
   (2026-10-11) added a **Class interface** to each of the four wrapper classes, served by the corresponding coclass
   — a CDL interface has no static members, so the static methods are declared on the interface COMO leaves for that
   (`IntegerStatic::Class` / `LongStatic::Class` / `ByteStatic::Class` /
   `ShortStatic::Class`). The caller `Probe`s it out and calls method by method:

   | Class | Static methods already exposed (`XxxStatic::Class`) |
   |---|---|
   | `CInteger` | `ParseInt`, `ToString`, `BitCount`, `HighestOneBit`, `LowestOneBit`, `NumberOfLeadingZeros`, `NumberOfTrailingZeros`, `Reverse`, `ReverseBytes`, `RotateLeft`, `RotateRight`, `Signum`, `Compare`, `Max`, `Min`, `Sum`, `HashCode`, `ToBinaryString`, `ToOctalString`, `ToHexString`, `ToUnsignedString`, `ToUnsignedLong`, `Decode`, `ValueOf` |
   | `CLong` | `ParseLong`, `ToString`, `BitCount`, `HighestOneBit`, `LowestOneBit`, `NumberOfLeadingZeros`, `NumberOfTrailingZeros`, `Reverse`, `ReverseBytes`, `RotateLeft`, `RotateRight`, `Signum`, `Compare`, `Max`, `Min`, `Sum`, `HashCode`, `ToBinaryString`, `ToOctalString`, `ToHexString`, `ToUnsignedString`, `Decode`, `ValueOf` |
   | `CByte` | `ParseByte`, `ToString`, `ToUnsignedInt`, `ToUnsignedLong`, `Compare`, `HashCode`, `ToHexString`, `Decode`, `ValueOf` |
   | `CShort` | `ParseShort`, `ToString`, `ReverseBytes`, `ToUnsignedInt`, `ToUnsignedLong`, `Compare`, `HashCode`, `Decode`, `ValueOf` |
   | `CBoolean` | `ParseBoolean`, `ToString`, `Compare`, `HashCode`, `LogicalAnd`, `LogicalOr`, `LogicalXor`, `ValueOf` |
   | `CFloat` | `ParseFloat`, `ToString`, `ToHexString`, `IsNaN`, `IsInfinite`, `IsFinite`, `Max`, `Min`, `Sum`, `Compare`, `HashCode`, `FloatToIntBits`, `FloatToRawIntBits`, `IntBitsToFloat`, `ValueOf` |
   | `CDouble` | `ParseDouble`, `ToString`, `ToHexString`, `IsNaN`, `IsInfinite`, `IsFinite`, `Max`, `Min`, `Sum`, `Compare`, `HashCode`, `DoubleToLongBits`, `DoubleToRawLongBits`, `LongBitsToDouble`, `ValueOf` |

   What `valueOf` and `decode` hand back is an **object**. Declaring them `[out] I<Xxx>&& result`
   is enough, and it is the same pattern as the group that "hands back a value".

   **2026-10-24, the five "read as unsigned" were added**: `compareUnsigned`,
   `divideUnsigned`, `remainderUnsigned` of `Integer`/`Long`, and the two
   `parseUnsignedInt`/`parseUnsignedLong` (the forms with a radix and the two that are decimal on their own).
   The declarations were added on `IntegerStatic::Class` (`core2.cdl`) and `LongStatic::Class`
   (`core/LongClass.cdl`). The implementation is in `CInteger.cpp`/`CLong.cpp`. Parsing shares
   `StringUtils::ParseUnsignedInteger/ParseUnsignedLong`. A 49-line line-by-line comparison
   is in §6.20 (all the same as Java). Two behaviors have to be stated first:
   - **a divisor of 0 answers `E_ARITHMETIC_EXCEPTION`** (Java throws `ArithmeticException`;
     this library already had this code. `BigDecimal::Divide`, three divisions in `BigInteger`, and
     `CMath::FloorDiv` all use it — my first version wrongly wrote "this library does not have this code" and answered
     `E_ILLEGAL_ARGUMENT_EXCEPTION`; see the correction at the end of §6.20);
   - **only a leading `+` is accepted**: `parseUnsignedInt("-1")` and `parseUnsignedInt("4294967296")`
     are both `E_NUMBER_FORMAT_EXCEPTION`, the same as Java.
   **2026-10-24, `getInteger`/`getLong` were added as well** (this is the last item of this tier): the property table exists
   (`System::GetProperty`/`SetUnchangeableSystemProperty`; `file.separator` and those
   are read from here). The text that is read is handed to `Decode` (so `"0x10"` is 16 and `"010"` is 8);
   a null name, a name not in the table, and text that is not such a number all answer "no object" (Java is null; it swallows
   both NPE and NumberFormatException). The form with a default hands the default back when there is no answer.
   A 23-line line-by-line comparison is in §6.21. This tier has **no "still missing"** from here.
   Note: the static methods of `ICharacter` (31) and `IMath` (59 overloads), in the second half of this round,
   were migrated together onto their own Class interfaces (see item 6 below). The instance interfaces keep only constants.
2. **Not implemented in COMO.** Packages such as `javax.net.ssl`, `org.xml.sax`, `java.util.zip`,
   `java.nio.channels`. COMO libcore has no corresponding component.
3. **Depends on Android platform behavior.** File paths, `System.getProperty`, time-zone data,
   ICU behavior, and so on. They have to be sorted out one by one. Not started.
4. **Surrogate-related Character methods not migrated.** In Android's `CharacterTest`,
   `isHighSurrogate`, `isLowSurrogate`, `isSurrogatePair`, `charCount`,
   `toCodePoint`, `codePointAt`, `toChars`, `codePointCount`,
   `offsetByCodePoints`, `reverseBytes`, and so on. COMO's `ICharacter` has no corresponding
   declaration, so there is nowhere to migrate them from — this is not an omission.
5. **jsr166 concurrency tests** require COMO's thread/concurrency primitives to match Java semantics. Of the 3408
   methods, only a small amount of observation has been done so far. Not migrated in bulk.
6. **The rule for exposing static methods (established this round; later new classes follow it)**: a CDL interface has no static
   members, so Java's static methods are all declared on the **`Class` interface under that coclass's own namespace**
   — `como::core::IntegerStatic::Class`,
   `BooleanStatic::Class`, `FloatStatic::Class`, `DoubleStatic::Class`,
   `ByteStatic::Class`, `ShortStatic::Class`, `LongStatic::Class`, served together
   by the corresponding coclass. The caller `Probe`s it out and then calls method by method. A few points:
   (a) the name `Class` can exist only once in a namespace, so each coclass
   opens a namespace of its own;
   (b) one `Class` interface holds only the static methods of its own coclass, and they are not mixed;
   (c) a method that hands back an object is declared `[out] I<Xxx>&& result` (`valueOf` and `decode`
   are like that), and a method that hands back a value is declared `[out] <Type>& result`. The two can coexist on the same interface.
   Two pitfalls that were stepped on are in fact two sides of the same root — **cdlc parses in a single pass: a type name was either
   already declared before, or forward-declared before**:
   (d) an interface name of an out parameter in CDL has to be written fully qualified (`como::core::IBoolean`) — a nested
   namespace does not look outward. A short name makes cdlc report "was not declared in this scope";
   (e) the `include` of a new `Class` interface has to come **after the interface it itself references** — the same
   error, another way of triggering it. Moving `ByteClass.cdl` to the front of core.cdl (earlier than `IByte.cdl`)
   → rc=255, `ByteClass.cdl [line 143, column 15] Type "como::core::IByte" was
   not declared in this scope`. That line is exactly `Decode`'s
   `[out] como::core::IByte&& result`; immediately after `IByte.cdl`, or at the
   end the way the tree has it → rc=0; moving `MathClass.cdl` to the front is also rc=0, because it references no interface.
   **This is not a dead constraint**: COMO CDL supports an **interface forward declaration**. Writing a body-less
   `interface como::core::IByte;` (file scope, fully qualified), or writing the
   short name `interface IByte;` inside that namespace, counts the name as declared first, and the include may sit anywhere — measured,
   both forms paired with "moved to the front" are rc=0. The forward declaration itself does not change the generated files: adding only it, and not moving
   the include order, the 674 generated files are **byte-for-byte identical** to the baseline (it only declares a name; it produces no
   interface and does not change metadata). The samples are docs/sample/ISatellite.cdl:19 and IPlanet.cdl:25 —
   two interfaces that reference each other break the cycle by it (note that in SolarSystem.cdl
   `interface ISun;` is the interface list inside the coclass body, not a forward declaration).
   **But moving an include itself has a cost**: the order of interfaces in the metadata changes with it, and the interface indices
   change with it. The generated files differ in 3 files, 33482 lines. So the tree keeps "the eight Class files at the end" and does not move them
   — together they reference quite a few of `IByte` / `IShort` / `IInteger` / `ILong` / `IBoolean` /
   `IDouble` / `IFloat`. Putting them at the end is certainly safe.
   Also: after CDL is changed, the generated headers in the test directories do not refresh themselves — `libcore.cpp` under that test directory
   has to be deleted and then make (`GENERATED_SOURCES` lists only this one file; cdlc is
   triggered by it). Otherwise what is compiled is still the old interface.
   **`ICharacter` and `IMath` have been migrated under the new rule (the second half of the same round, 2026-10-11)**:
   the 31 static methods of `ICharacter` moved to `como::core::CharacterStatic::Class`,
   and all the methods of `IMath` (59 overloads) moved to `como::core::MathStatic::Class`. Each of the two
   coclasses serves one more interface. Constants do not move — the batch of `MIN_RADIX`/`MAX_CODE_POINT`/directionality
   stays on `ICharacter`, `E`/`PI` stay on `IMath`, consistent with the existing practice of those six Byte-side classes that "constants stay on
   the instance interface". The instance interface is left with only constants. What the caller changes is the line that takes the interface
   (`CharacterStatic::Class::Probe(object)`). The method call itself did not move by one character.
   **The same kind still not done (this round did only the wrapper classes, Boolean/Float/Double, and Character/Math)**:
   `ISystem` (two clocks), `IModifier` (all of them), `IClass` (`forName` and the built-in type
   queries) — these three still declare static members on the instance interface. They are the remainder of the same thing, and they belong to
   a project-level decision; `valueOf`, `format`, `join`, `copyValueOf` of `CString`;
   the 24 statics of `CSystem` (among them `getProperty`/`getenv`/`lineSeparator` depend on
   a property table and an environment that COMO does not have); the surrogate/code-point batch of `CCharacter` (see item 4);
   "exact arithmetic" such as `addExact`/`multiplyExact` (Java puts them on the wrapper classes; COMO deliberately
   does not take them in; the note is written in MathClass.cdl); `StrictMath` has no corresponding coclass in COMO.
7. **12 methods in `ArrayListTest` cannot be migrated (checked one by one this round; not an omission)**, in three small groups:
   - **Default methods / stream APIs of Java 8 and later**: `test_forEach`, `test_forEach_NPE`,
     `test_forEach_CME`, `test_forEach_CME_onLastElement`,
     `test_forEachRemaining_iterator`, `test_spliterator`,
     `test_spliterator_CME`, `test_removeIf`, `test_sublist_spliterator` —
     COMO has no `Consumer` / `Predicate` / `Spliterator`. `IIterator` has only
     `HasNext/Next/Remove` (gap document G-11 records this). Of those, the two CME ones of forEach
     have a weak approximation in an existing test (changing the table during iteration → `Next` answers CME). The semantics are equivalent, but it is not the same
     API, so it does not count as migrated.
   - **Situations that can be constructed only by subclassing**: `test_removeRange` / `test_removeRangeII`
     (`RemoveRange` is protected and is not on the `IArrayList`/`IList` contract),
     `test_override_size`, `test_subclassing` (they need to override `size()`/`add()` and have the implementation
     go through virtual dispatch, while a COMO object is created by reflection via `CArrayList::New`) — the defect itself was
     reached through `SubList(...)->Clear()`. See §5.6.
   - **A race manufactured by "the source collection shrinks while it is being asked"**: `testConstructorWithConcurrentCollection`,
     `testAddAllWithConcurrentCollection`,
     `testAddAllAtPositionWithConcurrentCollection` — these need an anonymous derivation of
     `HashSet` on the test side and an override of `size()`; and COMO's `Constructor(ICollection*)` and
     `AddAll` only read `ToArray()`. They never ask `GetSize()`, so this race branch cannot be constructed.
8. **The parts of `HashtableTest` / `LinkedHashMapTest` that are not migrated (this round)**:
   - **Java 8 default methods and stream APIs**: `Hashtable`'s `test_forEach` ×3,
     `LinkedHashMap`'s ×3 and three `test_spliterator_*` — COMO's `IMap.cdl`
     has no `ForEach`, and the util side has no `Spliterator` type either.
   - **Observable only by overriding a protected member**: `Hashtable.test_rehash` (`Rehash()` is
     `protected void` and **not virtual**), and `LinkedHashMap`'s three
     related to `removeEldestEntry` (it is only `protected virtual`, and the CDL-generated
     `CLinkedHashMap` has no way to override it).
   - **Concurrency stretches that depend on Java monitor semantics**: `Hashtable`'s `test_isEmpty`,
     `test_size`, and `test_keySet_subtest0` each have a stretch of "under 10000 times of `synchronized(ht)`,
     size is constantly 1" race — COMO has only per-method `AutoLock(this)`. It has no counterpart of Java's
     reentrant monitor plus an explicit `synchronized` block. This stretch was not migrated.
   - **Depends on an anonymous subclass/stub on the test side**: `LinkedHashMap.test_putAll_Ljava_util_Map_Null`
     needs an `IMap` stub whose "`size()` answers 10 and `entrySet()` answers null" — judged to be
     the most likely single hit of this batch (see §8). Not done this round.
9. **`test_toURL` / `test_toURL2` of `FileTest` cannot be migrated (this round)**: COMO has
   the interface `como::net::IURL`, but **no coclass serves it** — `IURL.cdl` itself writes that
   those methods need `IURLConnection`, `IInputStream`, and `IURLStreamHandlerFactory`, and all three are absent.
   So `File::ToURL()` cannot hand anything out. This round changed it to **refuse**
   (`E_UNSUPPORTED_OPERATION_EXCEPTION`), rather than the original "answer NOERROR while not one character of the out-parameter was written".
   `test_toURI` / `test_toURI2`, the other way around, can be migrated. They were migrated this round. See §3.7 and §5.11.
10. **`test_loadFromXML` of `PropertiesTest` cannot be migrated (this round)**: reading XML needs a parser.
    There is none in the COMO tree (no expat under `external/`, and no other way of reading XML in the whole tree), so
    `loadFromXML()` cannot hand anything out. This round changed it from "answer NOERROR while nothing was read" to **refuse**
    (`E_UNSUPPORTED_OPERATION_EXCEPTION`), the same treatment as `File::ToURL` in §5.11.
    The `test_storeToXML` half, the other way around, can be migrated. 5 tests were migrated this round. See §5.12.
11. **The parts of `HashMapTest` that are not migrated (this round)**: `test_forEach` ×3 and three
   `test_spliterator_*` (no `ForEach`, no Spliterator); `testSerializationSelf`
   (COMO has no Java serialization); `MockMap` inside `test_putAllLjava_util_Map_Null` and
   `test_putAllLjava_util_Map` (needs an `IMap` stub on the test side);
   treeify/untreeify of 32768 entries inside `test_removeLjava_lang_Object` (needs a key class that "hashes the same but is not
   equal"); HARMONY-206's `ReusableKey` inside `test_getLjava_lang_Object`
   (needs a mutable key). Also: the 18 methods of `HashSetTest` were checked through once. The nine semantics of `add`/`remove`/
   `contains`/null/iterator/clone/equals/bulk operations/large scale are already covered by the existing 18 tests
   (`TestAddContainsAndRemove`, `TestNullIsAnElement`, `TestBulkOperations`,
   `TestEqualsAndHashCode`, `TestTheCloneIsASetOfItsOwn`, and so on). This round does not migrate them again;
   what remains unmigrated is `test_Serialization` (no serialization), `test_forEach` ×3,
   `test_spliterator` (no corresponding type).
12. **The large part of `jsr166` that cannot be migrated (this round advanced directory by directory; per-class status is in
   `docs/libcore/jsr166_tests_migration.md`)**: COMO has only 7 concurrent classes
   (AtomicBoolean/AtomicInteger/AtomicLong/ConcurrentHashMap/ConcurrentLinkedQueue/
   LockSupport/ThreadLocalRandom). Of the 93 files in jsr166-tests, only five can be matched. Of those,
   **`ThreadLocalRandom` has only the interface `IThreadLocalRandom` and no coclass** (`CThreadLocalRandom`
   does not exist in the generated files at all, and the class `ThreadLocalRandom` is not registered either). **`LockSupport.cpp` has source
   but the cdl has no `ILockSupport`**. Both **cannot be instantiated**, and not one test can be written. This round, directory by directory,
   finished and ran `ConcurrentLinkedQueueTest` (38 methods), `ConcurrentHashMapTest` (54), the three
   `Atomic*Test` (50), `LinkedListTest` (46), and `ThreadLocalTest` (3),
   and fixed 5 implementation defects. Reasons that do not apply, and reasons not migrated, are recorded line by line in
   `docs/libcore/jsr166_tests_migration.md`.

9. **This round (the thirtieth batch) checked, class by class, "whether an oracle can be put together" (the conclusion is written here, so later rounds
   do not try it all over again from the start)**:
   - `CStack` **can**: `java/util/Stack.java` together with the `Vector.java` it extends (copied in the twenty-fifth batch)
     compiles once the package name is changed. Checked line by line against ground truth. No defect.
   - `CDate` **can**: `java/util/Date.java` plus the whole `sun.util.calendar` set (7 files), package name
     changed, then three sites filled in (see §6.11), and it compiles. 6 tests migrated.
   - `CBigInteger` **cannot**: the arithmetic of `libcore/luni/.../java/math/BigInteger.java` is all on
     `java.math.BigInt`, and `BigInt` goes through `NativeBN` (native, OpenSSL's BN).
     `libcore.util.NativeAllocationRegistry` is the same thing — **a copy of it will not run**.
     Ground truth can only fall back to the desktop JDK's `java.math.BigInteger`, while this COMO copy was handwritten from that harmony
     version. The two are not the same implementation; the existing 66 tests already cover the 32
     methods of `BigIntegerTest` (including constructor boundaries, radix, arrays, primes, and the refused family), so it was not done.
   - `CLocale` **only half**: `java/util/Locale.java` plus `sun.util.locale` (ojluni,
     pure Java) can be compiled, but `libcore.icu.ICU` can only be left as a stub; and those ten ICU methods
     (`getDisplay{Language,Script,Country,Variant}`, `getISO3{Language,Country}`,
     `getISO{Countries,Languages}`, `getAvailableLocales`, `setDefaultLocale`)
     **are exactly the 14 that harmony's `LocaleTest` asks among its 27 methods**. The remaining 13 (three
     constructors, clone, equals, getLanguage/getCountry/getVariant, toString, hashCode,
     ROOT, getDefault/setDefault) have ground truth available, but the existing 19 tests cover them all.
   - `CSimpleDateFormat` **cannot**: `import android.icu.text.*` (its own
     `android.icu.text.SimpleDateFormat` is what does the work, and the field types are over there too), and this tree
     **has no android.icu at all** — it is a separate
     framework jar. Under `/home/xilong/Android80` there are only libcore and ojluni, and not even the source.
   - `CDecimalFormatSymbols` **cannot**: `import libcore.icu.LocaleData` +
     `libcore.icu.ICU`. Formatting symbols (decimal point, grouping sign, currency sign…) finally land on ICU's data;
     a stub would be compiling one's own data, and that is not ground truth.

10. **An oracle for `CSimpleTimeZone` can be put together (the eleventh machine of this round; see §6.12)**:
    `java/util/SimpleTimeZone.java` and `java/util/TimeZone.java` with package names changed, then the whole
    `sun.util.calendar` set (7 files) brought along with package names changed, and finally a stub that throws written for each of the four external
    dependencies of `TimeZone.java`, and it compiles. **The key is bringing the whole `sun.util.calendar` set along** —
    `SimpleTimeZone` counts days entirely on it (`AbstractCalendar.getNthDayOfWeek`,
    `BaseCalendar.getFixedDate`), and it itself is pure Java. Changing the package name is enough to compile it.

11. **An oracle for `CGregorianCalendar` can be put together (the twelfth machine of this round; see §6.13)**: on top of the eleventh machine's
    `sun.util.calendar` set, add the two classes `Calendar.java` and `GregorianCalendar.java`
    (package names changed), plus three stubs — `libcore.icu.LocaleData` (**it has to give numbers**: which day a week
    starts on, the minimum days of the first week; every Calendar asks as soon as it comes in), `libcore.util.ZoneInfo`
    (only for those two `instanceof`s; never instantiated), `CalendarDataUtility` (moved into a package of its own,
    only for ICU names of the `getDisplayName` kind). **The key is that the parent class has to be copied over too**:
    the foundation of `GregorianCalendar` is all in `Calendar.java` (the field table, `Complete`,
    the scheduling of `ComputeFields`). `java.util.TimeZone` inside `sun.util.calendar` has to be
    swapped for the copy as well.

12. **`StrictMathTest` (56 methods) is not "not done". It is "nowhere to migrate to". But the function contents have already been pinned (looked up clearly on 2026-10-28)**:
    COMO has no `CStrictMath` (there is no corresponding component for `java.lang.StrictMath` on this side), so not one of those 56
    `test_xxx` can be hung on. But looked at one by one, **the functions those 56 methods ask, `MathStatic::Class`
    is now missing none of** — those method names are Java's member names. What `test_nextAfter_FD` and `test_scalb_FI`
    ask is exactly what §6.97 and §6.98 just added. So their function contents are covered by `testMath`,
    and more strictly than that harmony batch: harmony's assertions are mostly "take one and have a look", while this side compares **bitwise**.

    | Method in `StrictMathTest` | COMO member | The test that covers it (`testMath`) |
    |---|---|---|
    | `absD/F/I/J` | `Abs` (four overloads) | `TestAbs`, `TheLeastIntegerHasNoAbsoluteValueThatFits` |
    | `acosD`, `asinD`, `atanD`, `atan2DD`, `cosD`, `sinD`, `tanD`, `cosh_D`, `sinh_D`, `tanh_D`, `toRadiansD`, `toDegreesD` | same names | `TestTrigonometry` |
    | `cbrt_D`, `expD`, `expm1_D`, `logD`, `log10_D`, `log1p_D`, `powDD`, `sqrtD`, `hypot_DD` | same names | `TestExponentialAndLogarithm` |
    | `ceilD`, `floorD`, `rintD`, `roundD`, `roundF` | same names | `TestRounding`, `RoundingGoesTowardsTheGreaterNumber`, `TiesAreSettledTowardsTheEvenNumber` |
    | `copySign_DD`, `copySign_FF` | `CopySign` (two overloads) | `ASignTakenFromOneNumberAndGivenToAnother` |
    | `getExponent_D`, `getExponent_F`, `IEEEremainderDD`, `ulp_D`, `ulp_f` | same names | `TestIeeeRemainderAndBits` |
    | `maxDD`, `maxFF`, `maxII`, `maxJJ`, the four `min` | `Max`/`Min` (four overloads each) | `TestMinMax`, `TheLeastOfTwoNumbersWhereOneIsNotANumber`, `TheLeastAndGreatestOfTheTwoZeros` |
    | `nextAfter_DD`, `nextAfter_FD`, `nextUp_D`, `nextUp_F`, `nextDown_D`, `nextDown_F` | same names (six) | `WhatJavaAnswersOfEachNumberAndOfEachWhole`, `TheFloatNextToOneOfThemAndTheOneTowardsADouble` |
    | `scalb_DI`, `scalb_FI` | `Scalb` (two overloads) | `ThePowerOfTwoScalingsOfBothKinds` |
    | `signum_D`, `signum_F` | `Signum` (two overloads) | `TestSignum`, `WhatIsAskedOfTheSignOfANumber` |
    | `random` | `Random` | `TestRandom` |

    So the treatment of this tier is **record it, do not migrate it**: if it were really migrated, what would be obtained is what the eleven lines above already have.
    Moving them over method by method would only write the same batch of assertions once more, and write them more loosely. **If someone later adds `CStrictMath`,
    these 56 methods can be moved over as a batch**, and then they will have somewhere to hang.

13. **30 coclasses that have never been named in any test source (counted on 2026-10-28, characterized one by one)**:
    the measure is "among 188 coclasses, not one `.cpp` in `test/libcore`, `test/bug_hunting`, or `test/stress`
    mentions it". **This is only "not named". It is not "not reached"** — for example
    `CFDBigInteger` is reached indirectly by the tests of `BigDecimal`/`FloatingDecimal` (the 58-line
    ground truth of §6.50 is it), and `CAttributedCharacterIteratorAttribute` is reached by MessageFormat's tests.
    What is truly untested falls into four groups by reason:

    | Group | Classes | Why untested |
    |---|---|---|
    | syscall structures | `CStructAddrinfo`, `CStructCapUserData`, `CStructCapUserHeader`, `CStructFlock`, `CStructGroupReq`, `CStructGroupSourceReq`, `CStructIfaddrs`, `CStructLinger`, `CStructPasswd`, `CStructPollfd`, `CStructStat`, `CStructStatVfs`, `CStructTimeval`, `CStructUcred`, `CStructUtsname` (15) | no corresponding class in Java (it calls native directly). This library makes them coclasses so they can be passed across RPC; **testing them is testing the generated getter/setter**. There is no expectation from Java to compare against |
    | needs a real kernel / a real socket | `CSocketOptions`, `CSocketTagger` | the former needs a real socket before options can be talked about; the latter is libcore's socket tagging (needs iptables/root); not in unit-test scope |
    | guards and permissions (semantics not settled) | `CBlockGuard`, `CCloseGuard`, `CPermissions`, `CPropertyPermission`, `CGetPropertyAction` | `CPermissions` on this side is a draft that "lets everything through" (§8 item 3). **To test it, the semantics have to be settled first**; what `CCloseGuard` reports is "collected without being closed", and it needs an exit that can be observed; `CBlockGuard` is a libcore policy hook, and this library has not connected it |
    | internal parts | `CICU`, `CLocaleData`, `CTimeZoneNames`, `CLibcore`, `COs`, `CPathClassLoader`, `CReporter` | the ICU data layer (ground truth is in icu4c, and has to be set up separately), the loader, line buffering, the reporter — they are parts of other classes, and have no contract of their own |

    This group **is not listed under "to be migrated"**: the `java.*` side has no test class of the same name to compare against (they have no counterpart among the 533 of §3 and
    `migration_status.md` either). To really test them, "this library's own
    contract" would have to be written first. That is a different piece of work.

14. **`String2Test` (65 methods): part of it was moved on the C++ side, and the coclass side was filled in after §6.102 as well (2026-10-29, two batches)**:
    COMO's `IString` has only 5 methods (`CompareTo`/`GetCharAt`/`GetLength`/`SubSequence`/`ToString`),
    so those 65 methods cannot hang on the coclass; but the C++ `String` (`como/runtime/type/comostring.h`)
    has a large half of them, so **the assertions were moved over as whole stretches to `testRuntimeString`** (that binary tests the C++ `String`):

    | Method moved from `String2Test` | Which test of `testRuntimeString` it lands in |
    |---|---|
    | `test_compareToLjava_lang_String` | `StringTheWayJavaHasIt.ComparingTwoOfThem` |
    | `test_compareToIgnoreCaseLjava_lang_String` | `ComparingWithoutCase` |
    | `test_replaceCC` | `ChangingOneCharacterEverywhere` |
    | `test_trim` | `TrimmingWhatIsAtTheEnds` |
    | `test_toLowerCase`, `test_toUpperCase` (the ASCII half) | `BothCases`, `WhatCaseBeyondAsciiAnswers` |
    | `test_charAtI`, `test_substringI`, `test_substringII`, `test_length` | `TakingItApartByCharacter` |
    | `test_toCharArray`, `test_Constructor$CII` | `ATextMadeOutOfAnArrayAndAskedForItsCharsBack` (§6.105, the coclass side) |
    | four `test_indexOf*`, four `test_lastIndexOf*`, two `test_startsWith*`, `test_endsWith` | three `StringSearch.*` tests added the same day (see B130) |

    **The second batch (the same day, §6.102)**: `IString` grew from 5 methods to 24 (indexOf /
    lastIndexOf / startsWith / endsWith / contains / isEmpty / trim / toLowerCase /
    toUpperCase / replace ×2 / substring ×2 / equalsIgnoreCase / compareToIgnoreCase /
    regionMatches ×2), so those 65 methods of `String2Test` **also have a landing place on the coclass side**.
    The criterion is the two ground-truth tables of `testCString` (3969 + 8000 lines). The rows in the table below that say "moved to the C++ side"
    now have a criterion on both sides.

    The rest are not migrated, by reason (written class by class, not silently dropped):

    - **Already added** (after 2026-10-29 these are no longer "no counterpart"): `toCharArray` (§6.105),
      the two constructors that "build from a character array" (§6.105), nine `valueOf` and two `copyValueOf`
      (`StringStatic::Class` of §6.106), two `regionMatches` (§6.102).
    - **No counterpart**: `intern`, `contentEquals`, `format` (in the `Formatter` family);
      the constructor that "builds from a StringBuffer" (`IStringBuffer` is not `ICharSequence`).
    - **What is asked is an encoding**: four `getBytes` — that is Charset's business.
    - **The contracts on the two sides differ to begin with**: `hashCode` (Java is base 31 over UTF-16 code units; this side is a hash of the bytes);
      out of range on `substring`/`charAt` (Java throws; this side clamps — see §5.46 and the note recorded in B111);
      the "same object" ones (`substring(0) == this`, `concat` always allocates) are an optimization, not a promise.
    - **No locale parameter**: `toLowerCase(Locale)`, `toUpperCase(Locale)`, and
      the `tr` locale test inside `compareToIgnoreCase`.
    - **SpecialCasing not done**: `"\u00df".toUpperCase()` is `"SS"` in Java; this side answers itself
      — recorded in known-issues **B131**. The test pins only the half on which the two sides agree.

15. **"Implemented, but nobody can call it" was searched systematically this time (2026-10-29)**: the `ECode Xxx::Member(`
    in the headers of 57 coclasses were matched one by one against the interface declarations they serve. **31 classes**, at a glance, have
    "methods that are not on the interface" (`CMath` 43, `CInteger` 31, `CCharacter` 31,
    `CLong` 30, `CFloat`/`CDouble` 15 each, `CShort`/`CByte` 11 each,
    `CBoolean` 10…). Looked up one by one, **they are all "the Class interface of static members"**:
    `MathStatic::Class`, `IIntegerClass`, `ICharacterClass` (`CharacterClass.cdl`,
    31 methods, not one more and not one less, matching the 31 of `CCharacter.cpp` exactly),
    `IFloatClass`, and the like — which means the **only entry** of these methods is that Class interface.
    Seen from the coclass side it is "not on the interface"; seen from the `Probe` side, not one is missing. The remaining few
    (`CString::Equals`/`GetHashCode`, `CURI`, `CChar`, `CInetAddress`) hang on
    `IObject`/`IInterface`, and should not be declared once more in each of their own interfaces.

    So **this family has no gap from here on**: `IString` (§6.102) is the last place that was truly
    "implemented, commented, and simply not exposed". The way of looking is left here too: take the `ECode` method names in the header and subtract the member names of
    "the interfaces that coclass serves + their `*Class` interfaces + `IObject`".
    What remains is the candidates. Then look at each one to see whether it is of the `IObject` family.
16. **The two families of `java.nio.charset` (2026-10-30; see §6.108).**
    Of the 71 methods of `CharsetTest`, 53 were migrated (including two encode/decode tables). The remaining 18 split into two families:
    those that **require building a `Charset` subclass oneself** (`testConstructor_*`, `testAliases_*`, and the mock tests
    "encoder is null" / "decoder is null") and the four that **were thought at the time to require registering a `CharsetProvider`**.
    **Checked again on 2026-11-01. The account has to be split in half**: the ones that really use `SettableCharsetProvider` are the four of the
    `*Provider` family (`testIsSupported_And_ForName_NormalProvider`,
    `testAvailableCharsets_NormalProvider`, `testForName_DuplicateWithBuiltInCharset`,
    `testForName_withProviderWithRecursiveCall`). They **still need a replaceable provider lookup**
    (Java takes it from `ServiceLoader`; harmony relies on its own `SettableCharsetProvider`).
    This side does not have one. Adding a globally replaceable lookup in production code for the sake of one test is not the way;
    and `testIsRegistered` and `testRegisteredCharsets`, which were counted into this family at the time, **do not want a provider** —
    ojluni's `isRegistered()` is a name rule (`Charset.java:743`). The account of those two is settled (§6.148).
    Also: the UTF-32 family differs from Java's byte-order/BOM rules (five places). The two `X-UTF-32*` names do not exist.
    Recorded in known-issues **B141**.

17. **The codec classes of `java.nio.charset` (2026-10-30; see §6.110).**
    Of `CharsetDecoderTest` (28 methods) and `CharsetEncoderTest` (29), everything that can ask the container contract was migrated;
    three kinds remain: `testCharsetDecoder`/`testCharsetEncoderCharsetfloatfloat*` and `testImpl*` (they require deriving
    `CharsetDecoder`/`CharsetEncoder` oneself and implementing `DecodeLoop`/`EncodeLoop`; that is the mock foundation);
    the eight `testDecodeCharBufferByteBuffer*Exception` (they require building a read-only output buffer and a "half a character" input,
    which belongs to the charset mapping itself); and the mapping tables, inside each charset's own subclass (`UTF8CharsetDecoderTest` and the like),
    of "this run of bytes should decode to these characters". **The mapping-table block was filled in on 2026-11-01** (the UTF-8 sample in the second half of §6.110,
    the full single-byte decode table, the four-way UTF-16 round trip, plus GB18030 from §6.138, the encode-direction
    full table, and the bytes-per-character); **the ten `testImpl*` (§6.139), the pair of constructor parameters (§6.140, which along the way fixed
    B174), the stepwise unmappable three levels / malfunction / breaking off in the middle (§6.141), and the other half of the illegal-state family
    (§6.142) were also filled in the same day**. The two codec test classes of `java.nio.charset` are asked through from here: of the 29+28 methods,
    what cannot be migrated is only the four that require `CharsetProvider` registration (§7.16).

18. **The buffer family of `java.nio`: a register of 9 main classes and 51 variant files (2026-11-01).**
    The 60 buffer-related files under the harmony `tests/java/nio` root had previously been scattered only as coverage decisions in §6.34/§6.35/
    §6.42, and were not registered by name. Filled in by the same approach as jsr166 §4.34:

    - **9 main classes** (`AbstractBufferTest` 13, `ByteBufferTest` 54, `CharBufferTest` 41,
      `Double/Float/Long/ShortBufferTest` 22–23 each, `ByteOrderTest` 2, about 240 methods in all):
      covered by `testTypedBuffers` (23 tests, **each test's `RUN_EACH_KIND` asks once across each of the seven types**) for the shared contract:
      allocate/wrap/relative and absolute get/put/whole-stretch copy/slice/duplicate/asReadOnly/mark/reset/clear/
      compact/order/equality and hash/one run table compared against Java) + `bytebufferviews` (15 tests, the
      seven views on a byte buffer) + `directbytebuffer` (9 tests) + `testMappedByteBuffer` (§6.143).
      The question of the two constants of `ByteOrderTest` is covered by the test `WhatJavaAnswersAboutTheOrder…`.
    - **51 variant files** (`Heap`×7, `Direct`×7, `ReadOnly`×22, `Slice`×4, `Duplicate`×3,
      `Wrapped`×8, about 75 methods of their own in all): **zero methods, or very few methods of their own; the constructor swaps in a supplier and reuses
      the main test class** — all 41 methods of ReadOnly's own ask "a write is refused", covered by
      `AsReadOnlyBufferRefusesWriting` (run once per type) and the view tests; Slice/Duplicate are covered by
      `SliceIsWhatIsLeftOfIt` / `DuplicateSharesTheContentsButNotThePlace`; the three families Heap/Direct/Wrapped
      are covered by the tests of the three entries `Allocate` / `AllocateDirect` / `Wrap`.
    - The channel family (`channels/`, **36 files** — the 21 written in the first draft of §7.18 was an undercount), destinations by sub-family:
      on 2026-11-01 `IFileChannel` grew from "a stub with only `Close`" to **18 methods**
      (`Close`/`IsOpen`/`Read`×2/`Write`×2/`GetPosition`/`SetPosition`/`GetSize`/`Truncate`/`Force`/`Map`/
      `Lock`×2/`TryLock`×2/`TransferTo`/`TransferFrom`, §6.144/§6.151/§6.153/§6.154/§6.155).
      `testFileChannel`, **23 tests**, covers the face of these 18 methods; of the 126 methods of `FileChannelTest`,
      **everything that can land on this face was asked**. What is still not migrated is listed by sub-family:
      **locking**, 15 — **migrated on 2026-11-01**: after `IFileLock` and the channel's four lock questions landed (§6.154), covered by
      five tests of `testFileChannel` (whole-file lock, the run and the overlap boundary, two shared locks, close releases the lock).
      The core of `FileLockTest`'s 8 and `FileChannelLockingTest`'s 6 is in these five tests (the lock's own `IsValid`/
      `IsShared`/`Overlaps`/`GetPosition`/`GetSize`/`Unlock`);
      **transfer between channels**, 23 — **migrated on 2026-11-01**: after `TransferTo`/`TransferFrom` landed (§6.155), covered by
      four tests of `testFileChannel` (positions on both sides, a non-zero target position, the tail and 0, five refusals);
      the parameters take `IFileChannel` (this tree has only one kind of channel). The contract writes this adaptation down.
      **`map`**, 10 — **migrated on 2026-11-01**: after `IFileChannel.Map` landed (§6.153), covered by
      five tests of `testFileChannel` (read-write mapping, a non-zero position, read-only, private, five refusals).
      No longer "structurally not migrated"; the remaining about 9 are miscellaneous items outside the constructors, and internal fixtures;
      **the socket and selector family** (`DatagramChannelTest` 132, `SocketChannelTest` 108,
      `ServerSocketChannelTest` 34, `SelectorTest` 20, `PipeTest` 3, `ChannelsTest` 19,
      `SinkChannelTest` 17, `SelectionKeyTest` 16, `SourceChannelTest` 14):
      **no longer zero from 2026-11-01** — a blocking `SocketChannel` is implemented (§6.156; a new directory of 5 tests covers
      connect/send and receive/local and remote ends/close/five refusals). The foundation `IoBridge` (Socket/Bind/Connect/Read/Write/
      Recvfrom/Sendto/Poll) was already there;      **all filled in by 2026-11-02**: non-blocking (`ConfigureBlocking` of §6.165) and
      multiplexing (`Selector`/`SelectionKey` of §6.166, on top of poll, the key set and the ready set, `wakeup` of §6.167),
      scatter/gather (§6.163), socket options (§6.164), half-close (§6.162), `DatagramChannel` (§6.158),
      `Pipe` (§6.159), the `Channels` helpers (§6.161);
      socket options, half-close, `DatagramChannel`, `Pipe`, the `Channels` helpers —
      **`ServerSocketChannel` was filled in the same day** (§6.157: `Bind` binds and then waits, `Accept` hands the connection
      over to `SocketChannel` to take in; three tests in the same directory);
      **18 `*Exception*Test`** (2–3 methods each) test the shape of Java exception classes. This side is ECode, so they do not apply;
      another 3 mock classes and `MapModeTest` are fixtures, not tests.


### 7.19 A list of whole classes that are missing: ranked by dependency, and the block of each (2026-11-02)

What remains of `java/util` and `java/lang` are classes **this side has not implemented**. They are not missed tests. The foundation of each was probed, and they are ranked by "whether it can
be done now":

| Class | Status | Block / foundation |
|---|---|---|
| `Timer` / `TimerTask` | **can be done** (suggested for the next batch) | the foundation is complete: `como/core/Thread.h`, `CPriorityQueue`; what has to be done is the scheduling loop and the timing tests |
| `Scanner` | can be done, but the amount of work is large | `IReader` and `como/util/regex` are both there; the Java 8 method face is very wide, and it needs one full round of effort |
| the `ResourceBundle` family | needs a design first | `IProperties` exists, but `getBundle`'s **class loading + locale fallback chain** has to be settled together |
| `WeakHashMap` | **blocked** | this side **has no `java.lang.ref` subsystem** (`Reference`/`ReferenceQueue`/`WeakReference`); building the reference stack first is a separate component |
| `EnumMap` / `EnumSet` | **blocked** | this side **has no `java.lang.Enum`** (`IEnum` is a leftover of `IDictionary`, not a Java enum); it has to take enum constants by reflection |
| 18 exception classes | **a model difference; not done** | this side expresses failure with `ECode` (a set of constants in `Exceptions.cdl`) and does not build exception objects; migrating them would only be empty shells |

**Conclusion**: `Timer` is the only one whose "foundation is complete and that can be finished in one round"; `Scanner` and `ResourceBundle` each need a round of their own;
`WeakHashMap` and `EnumMap`/`EnumSet` depend on whether the reference stack and enums are built first — **this is a project-level choice, not
a gap in test migration**.

## 8. Found but not yet changed (needs a project-level decision)

0-1. ~~**`SecureRandom` cannot be constructed at all in this tree**~~ — **the supplier layer was added on 2026-11-01**
   (see §6.145: `Sha1PrngSpi` + `CryptoProviderService`/`CryptoProvider` + default registration;
   the six contracts of `testSecureRandom` had `GTEST_SKIP` removed and were changed to hard assertions, and two were added, 8/8 all green).
   The whole class `java.security.SecureRandom` is there (`GetInstance` in three forms, `GetProvider`,
   `SetSeed` in two forms, `GenerateSeed`, `NextBytes` inherited from `Random`), but **not once can it be built**:
   `SecureRandom::GetDefaultPRNG` first asks "is there a provider that provides an algorithm called `CSecureRandom`"
   (`GetPrngAlgorithm`), and if there is not, it answers `E_ILLEGAL_STATE_EXCEPTION`. And in this tree:

   - `Providers::GetProviderList()` **starts out empty**. Nowhere registers a default provider;
   - the whole tree **has not one coclass that implements `IProvider`/`IProviderService`**, and there is no
     implementation of `SecureRandomSpi` either (`libcore/inc/como/security/SecureRandomSpi.h` has only the abstract base class;
     `grep -rn "ISecureRandomSpi" libcore/src` hits only the base class itself).

   So `CSecureRandom::New()` fails uniformly, while `new SecureRandom()` in Java always succeeds (the platform ships
   a provider). **This is not "the implementation was written wrong". A whole layer is missing**: to make it work, at least
   (a) an SPI implementation (`/dev/urandom` / `getrandom(2)`, or that SHA-1
   `SHA1PRNG` of Android's), (b) an `IProvider` and an `IProviderService` coclass under it,
   (c) one default registration. That is feature development, not a bug fix, so **it was not touched**.

   The criterion landed first: a new `test/libcore/como/security/securerandom` (6 tests,
   `testSecureRandom`), writing Java's contract down line by line — the same seed run twice produces the same run, another seed
   produces another run, reseeding starts over from the beginning, `GenerateSeed(n)` is exactly n bytes, `NextBytes` fills and the two times
   differ, and the answers it has as a `Random` are all inside the bounds. **These six are all `GTEST_SKIP` today**. The reason for the skip is written in
   the tests. **The day there is a provider, they start running on their own** (in the suite this binary is "PASSED, 0 tests").

   One log level was changed along the way: the two `Logger::E` in `SecureRandom.cpp` ("no implementation", "the
   Crypto provider is no longer supported") were changed to `Logger::W` — in both situations the caller gets an ECode.
   They are advisory information and should not be printed as an error log (the same rule as list §8.2).


0. ~~**`toString` of the four atomic classes differs from Java**~~ — **fixed on 2026-10-28** (see §6.101):
   Java's `AtomicIntegerArray`/`AtomicLongArray`/`AtomicReferenceArray` and
   `AtomicReference` all override `toString`. On this side not one of the four `ToString`s exists.
   They go through the `IObject` one (the object's own representation). What Java prints is:

   ```
   new AtomicIntegerArray(new int[]{1,2,3})        -> "[1, 2, 3]"
   new AtomicLongArray(new long[]{4,5})            -> "[4, 5]"
   new AtomicReferenceArray<>(new Integer[]{6,7})  -> "[6, 7]"
   new AtomicReference<>("hi")                     -> "hi"
   new AtomicReference<>((Object)null)             -> "null"
   new AtomicReference<>(new int[]{1,2})           -> "[I@73d16e93"   (the array does not override toString, so this is the object's own representation)
   ```

   And `AtomicMarkableReference`/`AtomicStampedReference` **do not** override in Java
   (the `AtomicMarkableReference@18b4aac2` kind), so those two agree with this side and must not be touched.
   The change is four new methods + four groups of text assertions (§6.101 records the line counts and the mutations).


1. ~~**`CompareTo` of the seven wrapper classes answers `NOERROR` for null, with `result = -1`**~~ —
   **fixed on 2026-10-24** (nine classes: the seven wrapper classes plus `CChar` and `CString`; see §5.30).
   Java should throw NPE, while COMO's own `BigInteger::CompareTo`, `File::CompareTo`, and
   `URI::CompareTo` had long answered `E_NULL_POINTER_EXCEPTION` — "the library disagrees with itself", and this time
   it was changed to follow the answer the same family already had.
2. ~~**(Re-measured on 2026-10-25; the location is more accurate) a NUL character inside `StringBuilder` cannot come out**~~ — **re-checked on 2026-11-01: the whole chain was fixed on the evening of 2026-10-25. This item is closed** (the next few paragraphs are the step-by-step measurement from then, kept as history):
   `java/lang/StringBuilder.java` says it clearly: when a builder is asked to be longer than the text already put in,
   every extra character is filled with U+0000, and `charAt(i)` has to be able to answer it. COMO does write those
   bytes in (this round `GetCharAt` can already answer U+0000), but a deeper layer cannot — 
   **COMO's own `String` stops on NUL**: the loop condition of `String::GetLength()` is
   `while (('\0' != *p) && (p < end))`, so the builder says it has 6 characters,
   and the run that `ToString()` hands out can answer only 5. This is a matter of the string type, not of the builder.
   To really change it, the `como/runtime/type/comostring.cpp` layer has to be touched first, and then the remaining ten `&& *p` in
   `AbstractStringBuilder` have to be deleted. This round did not touch it. Only this difference was kept.

   **2026-10-25, measured precisely which link it breaks at**: what `CStringBuilder::ToString` hands over is
   `String(mValue, mByteCount)` (the constructor that carries a byte count), and
   in `comostring.cpp:99-104` it first does `memchr(string, '\0', byteSize)` and then takes only up to before that NUL
   — that is, **the constructor that carries a byte count itself truncates by the C-string rule**, so NUL cannot enter String. Measured
   (a temporary test, deleted after the run): the builder says 6, `GetLength()` of what `ToString()` produces is **5**,
   `GetByteLength()` is 5, and the 6th character is not there at all.
   **Evening of 2026-10-25: one more way in was added** — a new
   `String(const std::string& string, Integer byteSize)`: take the bytes in **as they are**, following `byteSize`
   (`AllocFromUTF8` + `SetCharCount(CountCharsOf(...))`). NUL is no longer truncated, and `GetLength()`
   can therefore answer every character (measured: `std::string("ab\0cd", 5)` → `GetByteLength()==5`,
   `GetLength()==5`, `bytes` identical byte by byte; a negative `byteSize`, or one past the length, means "the whole string", and 0 means empty;
   `"a\0\xC3\xA9"` is 4 bytes and 3 characters). **Two boundaries that remained**: when the text **starts with NUL**,
   `IsEmpty()`/`GetByteLength()` still answer empty by the first byte; both walks of `GetChar` still treat NUL as the end
   (`GetChar(index)` answers `INVALID_CHAR` when it reaches a NUL). The test
   `ATextThatHoldsANulIsTakenWholeFromAStdString` of `testCString` (8 → 9 tests).
   2 mutation groups (truncate at the first NUL, do not record the character count) both red (`/home/xilong/hd8t/tmp/mut81.py`).

   **Closed on 2026-11-01: later that evening the whole chain was changed, and this item simply had not been changed to "fixed" in time.**
   Re-checked by measurement (`testCString` 21/21, `testStringBuilder` 29/29, rerun this round): `GetLength`/
   `GetUTF16Length` both walk by `p < end` (`end = mString + GetByteLength()`), `GetByteLength`
   is "buffer size − 1", `IsEmpty` is "the first byte is NUL **and** there is not one byte", both walks of `GetChar`
   go by `p < end`, `HashCode`/`Compare`/`Equals`/`IndexOf`/`LastIndexOf` go by the byte count of each side,
   `Substring`/`ToUpper`/`Replace` go through `FromBytes`; `CStringBuilder::ToString` is already
   `String::FromBytes(mValue, mByteCount)` too. **The tests that pin it** (all in the repository): `testCString`'s
   `ATextThatHoldsANulIsTakenWholeFromAStdString` (construction and length, the boundary of **starting with NUL**, GetChar),
   `ATextWithANulInItIsATextLikeAnyOther` (GetChar/Substring/IndexOf/LastIndexOf/StartsWith/
   EndsWith/Equals/GetHashCode/Compare/ToUpperCase/Replace across NUL),
   `ATextHandedToASearchIsReadByWhatItHolds` (the needle contains NUL), and `testStringBuilder`'s
   `SetLength` test (a NUL the builder grew still is the 6th character inside ToString).
   Related commits: `07eaa633` (std::string constructor), `78a3e240`, `f45b0340`, `e34c8f4e` (2026-10-25).

2. ~~**The boundary checks of `LinkedList` and `Vector` write ERROR to stderr**~~ — **changed on 2026-10-25**.
   `LinkedList::CheckElementIndex`/`CheckPositionIndex` (one each, and with them the private function `OutOfBoundsMsg`
   that exists only for them, deleted together) and **14** `Logger::E` in `Vector.cpp`
   (`Constructor(initialCapacity)`, the narrow array of `ToArray`, the growth cap, a negative of `SetSize`,
   the enumeration walking off the end, and out of range in `GetElementAt`/`InsertElementAt`/`RemoveElementAt`/`IndexOf`/`LastIndexOf`)
   were all deleted: out of range, and a capacity that is not positive, are answers already defined in the contract. The caller already gets them from the ECode.
   Writing another ERROR is only noise (this project's rule: an expected boundary condition does not enter the error log).
   There is no test, and none is needed: what was deleted is the log. Not one return value moved — `testLinkedList` 64/64,
   `testVector` 27/27, `testArrayList` 34/34, `testCollections` 11/11, and the full suite, stay as they were.
   **The same round, following this rule, scanned two more files**: the 17 in `ArrayList.cpp` and the 29 in `TreeMap.cpp`
   (a capacity that is not positive, an index out of range, `fromKey > toKey`, `key == nullptr`, a key that cannot be compared — all answers
   defined in the contract) were deleted together. `testArrayList` 34/34, `testTreeMap` 43/43, `testTreeSet` 20/20,
   `testLinkedHashMap` 24/24. **The 17 in `AbstractStringBuilder.cpp` were not touched**: half of them are
   `malloc` failure (a real environment error; keeping them is useful), and half are contract refusals of an index and a character. They are mixed together,
   and cutting them all at once is not appropriate.
3. ~~**`HashMap::PutMapEntries` does not check the answer of `GetEntrySet`**~~ — **fixed on 2026-10-24**
   (§5.31). A handwritten `IMap` stub (`GetSize` answers 2, `GetEntrySet` answers null, exactly the shape guessed
   above) brings it out with one question: **it is not a null dereference. It answers NOERROR and copies not one**
   (outside `AbstractMap` there is another `nullptr == entries` check). The same stub also tried out
   that when `GetEntrySet` answers a failure code, that code is swallowed.
4. ~~**The path that drops the eldest entry of `LinkedHashMap` is 0% covered**~~ — **covered on 2026-10-24**.
   The previous version said "it can only be derived from the C++ side, and that belongs to a project-level decision". In fact deriving once is enough: in the test,
   `class MapThatKeepsOnlyTwo : public LinkedHashMap` overrides
   `Boolean RemoveEldestEntry(IMapEntry*)` (`size() > 2`, consistent with the approach of those three Android tests),
   then `COMO_INTERFACE_IMPL_1(MapThatKeepsOnlyTwo, LinkedHashMap, ILinkedHashMap)`;
   `Clone` is pure virtual (one slot each on `IHashMap` and `ICloneable`). The stub adds one line answering
   `E_UNSUPPORTED_OPERATION_EXCEPTION` only so the class is not abstract — this path does not ask it.
   Test `TheEldestIsLetGoOfWhenTheTableSaysTo` (`testLinkedHashMap` 23 → 24):
   after putting four pairs, only the last two pairs remain, the order of one walk is those, and `Get(1)` answers "there is none"; **putting an existing key once more
   neither drops nor changes the order** (measured so in Java: `{k3=33, k4=4}`).
   Criterion: take the `RemoveNode(...)` statement out of `AfterNodeInsertion`, and that test goes red immediately
   (`/home/xilong/hd8t/tmp/mut77.py`). The `test_removeEldestFromSameBucketAsNewEntry`
   half is still not migrated (it needs a new entry in the same bucket to collide with the eldest entry; the stub would have to control the hash, and the cost is high).
5. ~~**The treeify/untreeify path of `HashMap` is 0% covered**~~ — **this item is wrong. Overturned by measurement on 2026-10-24**.
   Treeify is not walked only when "the hashes are the same": the bucket number is `(hash ^ hash>>>16) & (table length-1)`, so
   the family of integers `0, 64, 128, …` **all land in bucket 0** when the table length is 64, and likewise stretch that chain to eight. The thirty-seventh and
   the fifty-ninth batches' ground-truth tables of `testHashMap` / `testLinkedHashMap` already have such a test (that pair in the ground truth
   moves to the front, which is exactly the mark of that one treeify). **Criterion**: change `TREEIFY_THRESHOLD` in `HashMap.h`
   from 8 to 1000000 (equivalent to turning treeify off), and `testHashMap` goes red immediately; change it back and rebuild, 61/61.

6. **The moments of `Date` all match. The time-zone data has one place that does not (found this round, not changed)**: before 1901, Asia/Shanghai
   in the IANA time-zone data is given as the old local time +08:05:43 —
   `getTimezoneOffset()` of `new Date(-2208988800000L)` (1900-01-01) answers -485,
   and `getHours/getMinutes/getSeconds` answer 8/5/43; this library uniformly answers +08:00 (`-480`),
   that is, `TimeZone.getOffset` at that moment gives 28800000 rather than 29143000. The same difference
   exists for Asia/Kolkata (+05:21:10). US/New York (already -05:00 in 1900) and Europe/Berlin do not have it.
   This is the time-zone data itself, not `Date`'s algorithm. Changing it means touching the time-zone layer. Not touched this round.

7. **The short time-zone names inside `toString` can be answered only for those few of the United States (found this round, not changed)**: measured,
   `TimeZone.getDisplayName(false, SHORT, US)` — America/New_York answers `EST`, while
   GMT answers `GMT+00:00`, Asia/Shanghai answers `GMT+08:00`, Asia/Tokyo answers `GMT+09:00`,
   Europe/Berlin answers `GMT+01:00` (long names such as `China Standard Time` are all there). The root is in
   `SetStringArrayElement` of `libcore/src/libcore/icu/TimeZoneNames.cpp`: following the Android
   source comment, it **deliberately drops names that start with GMT** (saying the time-zone transition data that ships with icu4c is old). After they are dropped,
   `TimeZone::GetDisplayName` itself joins a `GMT+HH:MM` from the offset. **An oracle cannot judge who is right on this one** —
   the oracle's side is the desktop JDK's time-zone data (`CST`, `GMT`), while the Android copy goes through icu, and the two sides
   are not necessarily the same; so only the difference is recorded. What is affected is every place that writes a time zone into text (`Date.toString`,
   the `z` of `SimpleDateFormat`).

8. ~~**There is a statement of the same shape inside `Date::Normalize`**~~ — **already changed. Checked on 2026-10-24**:
   `Date.cpp:812` is now
   `ICalendarSystem::Probe(cal)->GetCalendarDate(mFastTime, cdate.Get());` (hands over a raw pointer,
   so it takes the "recompute in place" branch), and a comment above still explains why. It is still the same "no coverage"
   fact: only "the default time zone was changed during the run" reaches that branch (`tz != cdate.getZone()`).
   The existing testDate has never entered it once.

9. **`CGregorianCalendar` has three places that are not defects but that an oracle cannot judge (this round; all only recorded)**:
   (1) `hashCode` — neither Android's `Calendar` nor `GregorianCalendar` overrides it by value
   (it hands back the object's own hash). This library is the same. There is nothing comparable; (2) `toString` — the formats on the two sides
   are not the same to begin with, and comparing against it has no point; (3) **the "moment" of the two constructors `new GregorianCalendar()` and
   `new GregorianCalendar(Locale)`, which use the default time zone** —
   the oracle's side pins the default time zone to GMT (otherwise the ground truth changes with the host), while this library takes the host's time zone
   (on this machine it is Asia/Shanghai). The same wall clock is different milliseconds on the two sides. So those two constructors only
   ask fields (the fields are the same on both sides) and do not ask the moment.

10. **One name difference, and four dropped answers of the same shape (found this round; all only recorded)**:
   (1) Java answers `ArrayIndexOutOfBoundsException` on out of range. COMO answers
   `E_INDEX_OUT_OF_BOUNDS_EXCEPTION` (`IndexOutOfBoundsException`); the former
   is a subclass of the latter. What is refused is the same thing, so the value-by-value comparison of §6.14 treats these two names as
   the same one. The implementation was not changed for the sake of matching the wording.
   (2) `AbstractSequentialList::GetIterator` (AbstractSequentialList.cpp:129),
   the two `GetListIterator` of `Collections::Reverse`, `GetListIterator` of `Collections::UnmodifiableList`,
   and `HashSet::GetIterator` (HashSet.cpp:83) are all "discard the answer of the hand underneath,
   and hand out a walk that may be empty", the same shape as §5.28(a).
   **2026-10-25: `Collections::Reverse` and `UnmodifiableList::GetListIterator` have both been changed**
   — the former returns as-is when both walks fail or are empty (it returns `void`; all it can do is "not walk on"),
   and the latter `FAIL_RETURN`s and answers "handed back empty" as `E_NULL_POINTER_EXCEPTION`. **Neither site has a test**:
   the idea was to ask with an `IList` stub that "can answer an empty walk". It was tried once — when the stub derives from `AbstractList`,
   the `GetSize`/`GetListIterator` it overrides **cannot get the interface table** (`COMO_INTERFACE_IMPL_1(stub, AbstractList,
   IList)` binds those methods of `IList` onto `AbstractList`), so what is measured is `AbstractList`'s
   behavior, the same before and after the change (2 mutation groups were both green). The test judges nothing, and it was withdrawn. The remaining three sites
   (`AbstractSequentialList`, `HashSet`) have a hand underneath that is the class's own. External input cannot get in. Still not changed.

11. **The timing of the NPE of `new StringTokenizer(text, null)` differs (looked up clearly on 2026-10-26; recorded only, not changed)**:
   Java's constructor accepts null (there, `delimiters == null` means "not one delimiter",
   and `setMaxDelimCodePoint` leaves the maximum delimiter code point at 0). The first ask of `hasMoreTokens`/`nextToken` is when it NPEs, inside
   `skipDelimiters`; on this side `StringTokenizer::Constructor` answers
   `E_NULL_POINTER_EXCEPTION` at the door. The tokenizer handed out on both sides is unusable (Java's blows up on the first ask).
   The difference is only "which call takes the hit", so the implementation is not changed, and this question is not written into the table of §6.30.
12. **`ByteBuffer.getChar()` takes four bytes on this side; Java takes two (looked up clearly on 2026-10-26; only the document was changed)**:
   `libcore/cdl/como/io/IByteBuffer.cdl` originally wrote that GetChar/PutChar "take two bytes, and the position advances by two",
   while the implementation (`HeapByteBuffer::GetChar`/`PutChar` → `Bits::GetChar/GetCharB/GetCharL`) takes four,
   `NextGetIndex(4, …)`, `CheckIndex(index, 4)`. Four is the use on this side: `Char` in COMO is a
   **code point**, not Java's two-byte UTF-16 unit, so on the "buffer seen as a character buffer" side each character is four bytes too
   (the existing assertion `remaining / 4 == capacity` in `testByteBufferViews` pins exactly this). Measured comparison:
   put one `putInt(1)` into 4 bytes (big-endian is 00 00 00 01) and then `getChar()`. Java answers 0 (the first two bytes);
   this side answers 1 (the four bytes read together, a code point 1). **What was changed is the document, not the implementation**: the four "two bytes" were changed to
   four, and the reason was written down. One more test, `ACharTakesFourBytesHereBecauseACharIsACodePoint`, pins the width on this side.
   Anywhere that ports Java's `ByteBuffer` byte by byte and also uses `getChar`/`putChar` has to be recomputed at four bytes.



13. **Write after close, and flush after close: Java still accepts them; this side refuses (looked up clearly on 2026-10-27; recorded only, not changed)**:
    `BufferedOutputStream` in Java **does not itself record "it was closed"** (`FilterOutputStream` has
    `closed` and `ensureOpen`, but `write` of `BufferedOutputStream` does not call it), so after close
    `write` only writes the bytes into the buffer and answers success, and `flush` only asks the one underneath (if the one underneath is
    `ByteArrayOutputStream`, it minds nothing) — the oracle measured that `b:61;c;b:62` and `c;f` both answer success.
    This library makes close into "empty the buffer, drop the one underneath". `EnsureOpen` can recognize it, so these two sites answer
    `E_IO_EXCEPTION`. This is the stricter choice, and an existing line in the directory,
    `ClosedStreamRejectsFurtherWrites`, is written exactly this way, so **the implementation is not changed**: of the 25 lines of that table,
    the three lines that would stick out were deleted, and one more test, `AWriteAfterClosingIsRefusedHereThoughJavaTakesIt`,
    asserts this library's refusal. Changing it would mean changing that existing test and the contract text of the CDL together.

14. **`toUnsignedString(i, radix)` for a radix outside the bounds: Java falls back to decimal; this side refuses (looked up clearly on 2026-10-27; recorded only, not changed)**:
    the oracle measured that `Integer.toUnsignedString(-1, 0/1/37/-1)` all answer `4294967295` (Java's
    `Long.toString(long, radix)` treats `radix < 2 || radix > 36` as decimal uniformly), and **never throws**.
    This library answers `E_NUMBER_FORMAT_EXCEPTION`, and the contract at this site in `core2.cdl` is written
    "A radix outside MIN_RADIX to MAX_RADIX is refused with E_NUMBER_FORMAT_EXCEPTION".
    `TestIntegerToUnsigned` in the directory asserts exactly that — it is **a choice written into the contract**, not a missed change,
    so it is only recorded and not changed. Changing it would mean changing that CDL sentence and that existing test together.

15. ~~**`Byte.compare` and `Character.compare` are also "answer the difference"**~~ — **all collected, 2026-10-27**:
    in Java, `Short.compare`, `Byte.compare`, and `Character.compare` are all `return x - y`.
    Only `Integer.compare` and `Long.compare` are normalized to -1/0/1. Short and Byte originally answered the sign,
    and were each changed against a newly fitted 57-line ground-truth table (§5.40, §5.41); **`Character.compare` was not wrong to begin with**
    — `Character::Compare` in `libcore/inc/como/core/Character.h` is already `return x - y`.
    Listing this one alongside Byte earlier was a misrecording. The 40-line table of §6.62 can testify (green both before and after the change).

16. **`toRadians` and `toDegrees` cannot take this machine's JDK as ground truth (looked up clearly on 2026-10-27; recorded only, not changed)**:
    Android 8's `java.lang.Math` is written `angdeg / 180.0 * PI` and `angrad * 180.0 / PI`
    (`libcore/inc/como/core/Math.h` is exactly these two statements), while this machine's JDK 17 changed to multiplying by a precomputed
    constant, so the same batch of inputs differs by 1 ulp:

    ```
    toRadians(3.0)     JDK 17 3faacee9f37bebd6    Android/this library 3faacee9f37bebd5
    toDegrees(1e100)   JDK 17 55105f412f4733f4    Android/this library 55105f412f4733f5
    ```

    This library agrees with the source it was ported from, so this is not a defect. It is **a different oracle version**: taking the JDK as ground truth
    would judge a correct implementation red. The table of §6.63 therefore takes these two columns out, and the other twelve columns are asked as they are. Fitting ground truth to these two questions later
    means first changing the package name of that Android `Math.java` and compiling it as the machine.

17. **A window that starts before the bytes: Java can build it, and the first read is what throws; this library refuses at construction time (looked up clearly on 2026-10-27; recorded only, not changed)**:
    `new ByteArrayInputStream(buf, -1, 2)` **does not report an error** in Java — the constructor only records the start and the end
    (`pos = offset; count = min(offset+length, buf.length)`). The first `read()` is what goes past the front of the array,
    and what it throws is `ArrayIndexOutOfBoundsException`. This library checks in the constructor
    `offset < 0 || offset > length || length < 0`, and answers `IllegalArgumentException`.
    Both are refusals, but **the kind of exception and the time of the error both differ** (one at construction time, one at the first read).
    This library's form is earlier and clearer. Changing back to Java's form would mean a bounds check on every read, and the cost is out of proportion to the gain,
    so the table of §6.66 takes this line out and writes another test that pins this library's choice. A window that **extends past the end** behaves
    the same on both sides (truncated, no error reported).

18. **`skip(-1)`: Java's FileInputStream throws IOException; this library answers -1 and reports no error (looked up clearly on 2026-10-27; recorded only, not changed)**:
    Java answers `IOException` (Negative seek offset); `InputStream`'s contract only says "a number not greater than zero
    answers 0", so of the three approaches (throw, answer 0, answer -1) Java chose to throw, and this library chose to answer -1 with an ECode of
    `NOERROR` (the log has one sentence, Seek error). The table of §6.70 therefore takes this line out, and another test
    `ASkipOfANegativeNumberAnswersMinusOneHere` pins this library's approach. What a change would change is the judgment "does a negative
    skip count as an error", not some miscalculation.

19. **A zero calling `stripTrailingZeros()`: Java answers ZERO; this library answers it as it stands (looked up clearly on 2026-10-27; recorded only, not changed)**:
    Java's `BigDecimal("0.000").stripTrailingZeros()` answers `0` (scale 0, precision 1) — the javadoc
    writes explicitly "If this BigDecimal is numerically equal to zero, then BigDecimal.ZERO is returned".
    This library answers `0.000` (scale 3), because it was ported from that Android (Harmony) source, which at the
    start of `StripTrailingZeros` has a comment: "Preserve RI compatibility, so BigDecimal.equals
    (which checks value *and* scale) continues to work". This library kept that behavior along with it.
    The table of §6.74 therefore takes the two "strip of zero" lines out, and another test
    `AZeroKeepsWhatItStandsAsWhenTrimmedHere` pins this library's approach; a change on either side goes red.

## 8.5 Those two calendar tests depend on the machine's default time zone (looked up clearly on 2026-10-24, and fixed)

The previously recorded "two inconsistencies of `testCalendar` on the aubsan tree" was looked up clearly: **it is a problem of the test, not of the implementation**
— `TestTheMomentThatIsCompared` and `TestTheZoneThatIsKeptAndChanged` both take "this machine's
default time zone" as Greenwich (the latter also compares directly against `ZoneOfGmt()`), so

- on the release tree, `TZ=America/New_York ./testCalendar` is **red the same way** (both lines red) — this is the decisive
  one: all green when TZ is unset is only because this machine happens to be in `Asia/Shanghai`;
- the aubsan binary going red when one test is run alone, and green when the whole is run, is the same thing showing up under a different "default zone".

The change: add a `MakeTheDefaultZoneGreenwich()` (`GetTimeZone("GMT")` and then `SetDefault`),
call it once at the start of each of those two tests, and take it back with `SetDefault(nullptr)` at the end (`nullptr` means "follow the machine
again"). After the change, the release tree is
**37/37** under each of the four `<unset>` / `America/New_York` / `UTC` / `Asia/Tokyo`.

**Correction (looked up clearly later the same day): the claim above that "that aubsan tree drops `GetTimeZone` back to GMT" is false.
It was my own environment that was not fully set.** The real reason is written in the log:

```
E ERROR ZoneInfoDB: Couldn't find any tzdata file!
```

Time-zone data **looks for a file by environment variable** (`libcore/src/libcore/util/TimeZoneDataFiles.cpp`):
the two places `DATA_PATH` + `/misc/zoneinfo/current/tzdata` (the local copy, 499 KB, is in
`/home/xilong/como/como/data/...`) and `COMO_ROOT` + `/usr/share/zoneinfo/tzdata`.
If neither can be found, everything falls back to GMT. When I ran the binary by hand in order to rule out "is it a libcore change", I gave only
`LIB_PATH`/`LD_LIBRARY_PATH`, and **not `DATA_PATH`**, so the aubsan `testTimeZone` went from 13/13
to 0/10 — stuffing the release `libcore.so` into the aubsan bin and running again is of course red the same way (the same cause).
At the time it was misjudged as "that tree's binary and headers are out of sync".

**Lesson (applies every time a test binary is run by hand)**: `LIB_PATH`, `LD_LIBRARY_PATH`, `COMO_ROOT`, and
`DATA_PATH` all four have to be present. The least trouble is still `source build/envsetup.sh` plus the corresponding target function. Do not give
only one or two of them. After they were filled in, on the aubsan tree `testTimeZone` is 13/13, `testCalendar` is 37/37,
and `testDate` is 16/16, consistent with release.

## 9. Regression baseline

**2026-10-31 (the `ByteBuffer` factory entered the interface: `CByteBufferFactory`, `testTypedBuffers` 22 → 23 tests)**: release full suite **240 binaries / 238 passed / 0 failed / 2 skipped / 3675 tests** (previous 3674, **+1**); on the aubsan tree `testTypedBuffers` **23/23**, zero sanitizer reports. Filled in following the structure of the char copy: `IByteBufferFactory` + `CByteBufferFactory` + one line in the generated-source list; and, preventively, NPE was added for an empty array of `ByteBuffer::Wrap` (the char copy had been caught by fuzz in a segmentation fault of the same kind). Criterion compared against JDK 17: `Allocate(4)` is `4/0/4` and not direct, `AllocateDirect(4)` has `IsDirect` true, `Wrap(byte[5],1,2)` has capacity 5 / position 1 / limit 3, and `Put(2,9)` writes back into the original array. Fuzz has zero FAULT on the new entry. See §6.137.

**2026-10-31 (the `CharBuffer` factory entered the interface: `CCharBufferFactory`, `testTypedBuffers` 21 → 22 tests)**: release full suite **240 binaries / 238 passed / 0 failed / 2 skipped / 3674 tests** (previous 3673, **+1**); on the aubsan tree `testTypedBuffers` **22/22**, zero sanitizer reports. Following the two-part form of `File.h`, `ICharBufferFactory` + `CCharBufferFactory` were added (the generated-source list also needs one more line); as soon as the new entry was exposed, `bug_hunting/libcoreargs` caught three sites: `Wrap` given an empty array / empty text **segfaults** (changed to NPE), and `Allocate(INT_MAX)` hands out an 8 GB buffer and the process cannot hold up (changed so that more than 2 GB−1 bytes answers `E_OUT_OF_MEMORY_ERROR`). After the three sites were fixed, the fuzz test turned from red to green. See §6.136.

**2026-10-31 (B173, one more: a copy of a cut stretch, `testAttributedString` 14 → 15 tests)**: release full suite **240 binaries / 238 passed / 0 failed / 2 skipped / 3673 tests** (previous 3672, **+1**). On `abcdef`, `cd` carries a mark, copied from 1 to 5. The answer is `bcde` and the mark lands on 1..3 — the two truncation branches that were fixed were actually walked once; also, the "walk forward by run" loop was filled in as a form that is certain to advance. See the end of §6.135.

**2026-10-31 (the infinite loop and the dropped marks of `formatToCharacterIterator`, B173; `testMessageFormat` 34 → 35, `testAttributedString` 13 → 14 tests)**: release full suite **240 binaries / 238 passed / 0 failed / 2 skipped / 3672 tests** (previous 3670, **+2**); both binaries on the aubsan tree all green, zero sanitizer reports. The previous batch's test hung while walking this path. Following it caught two sites: when `AttributedString` copies from an iterator, **the loop that reads the text never advances** (the same character is read for a lifetime), and when taking a run **the two range comparisons were written backwards** (a run that covers the whole stretch cannot copy even one mark over). Both sites are on the only path through `MessageFormat.formatToCharacterIterator` — that API therefore **never returns**. After the fix, the mark counts of `1,234 x` match JDK 17 character by character (`2,3,2,2,2,0,1`). Along the way the `FormatToCharacterIterator(Array<IInterface*>)` overload was added, and the "multiple values cannot be reached" filed by the previous batch was closed. See §6.135.

**2026-10-31 (the first criterion of `formatToCharacterIterator`, `testMessageFormat` 32 → 34 tests)**: release full suite **240 binaries / 238 passed / 0 failed / 2 skipped / 3670 tests** (previous 3668, **+2**). This family previously had zero tests in the whole library: a number written out through `IFormat::FormatToCharacterIterator`, and every character of `1,234.5` carries at least one mark (consistent with Java); the same call on `IMessageFormat` refuses **a single value** (Java throws CCE; this library answers NPE). **Two places that cannot be reached, filed**: `IMessageFormatField` is an empty interface, and "which place" cannot be asked; multiple values want `IArrayHolder`, and the test can get only a `Triple`-shaped stub. See §6.134.

**2026-10-31 (where a run of `AttributedString` breaks, `testAttributedString` 12 → 13 tests)**: release full suite **240 binaries / 238 passed / 0 failed / 2 skipped / 3668 tests** (previous 3667, **+1**). Migrated harmony's two `addAttribute` (with a range / without a range): putting the same value on the same stretch once more, Java **breaks the run anyway** (`[0,1)`+`[1,4)`). Only changing the value turns it into three stretches, and the two ends do not change. The first version of the test was written as "adjacent equal values should merge". After it went red, the JDK was asked and it was corrected; **consistent with Java. No defect caught**. See §6.133.

**2026-10-31 (the eighteen marks of `DateFormat.Field` entered the interface (B171 closed), and the empty mark of `OfCalendarField` (B172); `testSimpleDateFormat` 28 → 29 tests)**: release full suite **240 binaries / 238 passed / 0 failed / 2 skipped / 3667 tests** (previous 3666, **+1**); on the aubsan tree `testSimpleDateFormat` **29/29**, `testDateFormatField` 2/2, zero sanitizer reports. The marks and `OfCalendarField` were added to that `Class` of `SimpleDateFormatClass` (a second `Class` was not opened, avoiding the same-name pitfall); along the way **B172** was fixed: `OfCalendarField(ZONE_OFFSET)` originally answered NOERROR + an empty mark, and Java throws IAE — changed so that out of range and a space are both refused, and that line of `Logger::E` was removed. A `FieldPosition` built by mark can be asked now too (it comes back carrying the mark, 0..7, `MONTH`). See §6.132.

**2026-10-31 (`FieldPosition` and `DateFormat.Field`: `testSimpleDateFormat` 27 → 28 tests, B171 filed)**: release full suite **240 binaries / 238 passed / 0 failed / 2 skipped / 3666 tests** (previous 3665, **+1**). `MMMM d, yyyy` writes 2020-01-15T10:30Z in UTC and is handed a `FieldPosition(MONTH)` built by calendar field number: the text is `January 15, 2020`, the month is 0..7, the year is 12..16, `GetField` is that field number, and `GetFieldAttribute` answers empty (Java also answers empty for a position built by number — the first version of the test was written wrong, and has been changed). **B171 filed**: the eighteen constants of `DateFormat.Field` and `OfCalendarField` have no cdl exposure. A position built by mark, and the fact that `OfCalendarField(-1)` should be refused, cannot be asked; adding them means touching cdl and the deploy list, a batch of its own. See §6.131.

**2026-10-31 (what each place of `MessageFormat` is written with, `testMessageFormat` 31 → 32 tests)**: release full suite **240 binaries / 238 passed / 0 failed / 2 skipped / 3665 tests** (previous 3664, **+1**). Migrated harmony's four families `getFormats`/`getFormatsByArgumentIndex`/`setFormatByArgumentIndex`/`setFormats` (previously zero coverage): the number of places agrees with the pattern, one that was never given is empty, giving place by place and giving the whole stretch agree, a place past the range is not refused (Java accepts it and forgets it), and "giving empty" is not "never given". **All consistent. No defect caught**. See §6.130.

**2026-10-31 (the factories of `DateFormat` added to the interface, `testSimpleDateFormat` 26 → 27 tests)**: release full suite **240 binaries / 238 passed / 0 failed / 2 skipped / 3664 tests** (previous 3663, **+1**); on the aubsan tree `testSimpleDateFormat` **27/27**, zero sanitizer reports. Added `SimpleDateFormatClass.cdl` (ten methods of `SimpleDateFormatStatic::Class`), hung on `CSimpleDateFormat` rather than on `IDateFormat` (the latter is served by four coclasses); the statics of `DateFormat` keep their original names, relying on C++ name hiding plus an explicit `DateFormat::` call. Callers inside the library were not changed by one line. See §6.129.

**2026-10-31 (the thirteen months of `DateFormatSymbols`, B170, `testDateFormatSymbols` 6 → 8 tests)**: release full suite **240 binaries / 238 passed / 0 failed / 2 skipped / 3663 tests** (previous 3661, **+2**). Pinned Java's six shapes (months 13, short month names 13, weekdays 8 with the 0th empty, short weekdays 8, am/pm 2, eras 2), and added the as-is answer of one `setZoneStrings` line. Fixed **B170**: `GetMonths()` originally answered 12 (taking LocaleData's twelve month names directly). Java answers 13 (the thirteenth empty); the pad was added only on the initialization side — the JDK was asked afterwards, and the six setters **do not pad** (`setMonths` given two answers two). The guards added in the first version were all withdrawn. See §6.128.

**2026-10-31 (the zone-name / week-year letters and the localized pattern of `SimpleDateFormat`, `testSimpleDateFormat` 24 → 26 tests)**: release full suite **240 binaries / 238 passed / 0 failed / 2 skipped / 3661 tests** (previous 3659, **+2**). The zone-name letters missing from the original table were added: `z`/`zzzz`/`Z`/`ZZ`/`X`/`XX`/`XXX`/`Y` compared line by line against JDK 17 (2020-01-15 10:30 UTC), plus `applyLocalizedPattern` ↔ `toPattern` reading each other. **B169 filed**: `ZZZZZ` is written `GMT+00:00` by this library and `+0000` by Java; not fixed. The test asks only one `Z` and two `Z`. See §6.127.

**2026-10-31 (the eight rounding rules of `DecimalFormat`, `testDecimalFormat` 13 → 16 tests)**: release full suite **240 binaries / 238 passed / 0 failed / 2 skipped / 3659 tests** (previous 3656, **+3**). Eight `RoundingMode` × four numbers that can be represented exactly, cell by cell against JDK 17; everything `UNNECESSARY` should refuse is refused; the integer shape breaks ties to even by default; `setDecimalSeparatorAlwaysShown`/`setGroupingSize`/`toPattern`, all three consistent. **B168 filed**: a number such as 2.35, "a tie in decimal but not in binary". Java treats the shortest representation as the tie; this library uses the exact value. `HALF_DOWN` is therefore 2.4 on one side and 2.3 on the other; not fixed. The test uses only numbers that can be represented exactly, so the difference is not locked into an assertion. See §6.126.

**2026-10-31 (the four factories of `NumberFormat` added to the interface, `testNumberFormat` 4 → 5 tests)**: release full suite **240 binaries / 238 passed / 0 failed / 2 skipped / 3656 tests** (previous 3655, **+1**); on the aubsan tree `testNumberFormat` **5/5**, `testMessageFormat` **31/31**, zero sanitizer reports. Added `NumberFormatClass.cdl` (`NumberFormatStatic::Class`: `GetInstance`/`GetNumberInstance`/`GetIntegerInstance`/`GetCurrencyInstance`/`GetPercentInstance`, two overloads each, + `GetAvailableLocales`), served by `CDecimalFormat` and forwarded to the library's `NumberFormatFactory`; the C++ statics of `NumberFormat` were renamed to `New*` (`GetInstance` is a private factory and was kept). **Not placed on `CChoiceFormat`**: it already has a `ChoiceFormatStatic::Class`. Two `Class` names in the same TU cannot be told apart (it was first tried on the `NumberFormat` base class, and `ChoiceFormat.cpp` immediately reported `reference to 'Class' is ambiguous`). The new test asks the metadata side for the four shapes and the available-locale table. The answers agree with the `NumberFormatFactory` line.

**2026-10-31 (the four shapes of `NumberFormat` changed to go through `NumberFormatFactory`, `testNumberFormat` 3 → 4 tests)**: release full suite **240 binaries / 238 passed / 0 failed / 2 skipped / 3655 tests** (previous 3654, **+1**). The four shapes the previous batch had pieced together with equivalent patterns — this batch found the library already had `NumberFormatFactory` (a C++ facade; the header is in the deploy list), so it was changed to go through it. What is asked is **the factory's defaults**, not a pattern I pieced together myself: formatting, grouping, HALF_EVEN rounding, minimum/maximum fraction digits, and reading back of number/integer/percent/currency all agree with JDK 17; plus "the available-locale table is non-empty, and a factory without a place can be built too".

**2026-10-31 (nine questions of `Character` and two new methods, B167; `testCharacter` 18 → 19, `testFile` 17 → 18 tests)**: release full suite **239 binaries / 237 passed / 0 failed / 2 skipped / 3651 tests** (previous 3649, **+2**); on the aubsan tree `testCharacter` **19/19**, `testFile` **18/18**, zero sanitizer reports. 39 code points × 9 questions, taken line by line from JDK 17: everything agrees except the two newly added methods; `isJavaIdentifierStart`/`isJavaIdentifierPart` **did not exist at all** before. While adding them it was also found that ICU's `u_isJavaIDStart` excludes Nl (Java counts it as a letter), so they were handwritten by Java's rules rather than copied across. Also added four self-description questions of `File` (seven path shapes × toString/getPath/hashCode/isAbsolute/getAbsolutePath). No defect caught.

**2026-10-31 (the property / environment / security-manager side of `System` added to the interface, `testSystem` 4 → 7 tests)**: release full suite **239 binaries / 237 passed / 0 failed / 2 skipped / 3649 tests** (previous 3646, **+3**); on the aubsan tree `testSystem` **7/7**, zero sanitizer reports. Added `SystemClass.cdl` (`SystemStatic::Class`: two overloads of `GetProperty`, `GetEnv`, `GetLineSeparator`, `GetSecurityManager`). `CSystem` gained this base interface and forwards to the statics of `System`; along the way `CheckKey`'s "null / empty string" was split into the two answers NPE/IAE, and two `Logger::E` of boundary conditions were removed. `GetOut`/`GetErr` did not come in (`IPrintStream` is in another cdl module, and an `&&` out-parameter requires a complete declaration). The reason and the fallback are written in §6.123. This runtime's property table does not have names Java is certain to have, such as `java.version`. The test pins that and files it.

**2026-10-31 (B166 closed: `ToLowerCase`/`ToUpperCase` build one String from one character; `testCString` 20 → 21 tests)**: release full suite **239 binaries / 237 passed / 0 failed / 2 skipped / 3646 tests** (previous 3645, **+1**); on the aubsan tree `testCString` **21/21**, **`test/bug_hunting/libcoreargs` turned from red to green**, zero sanitizer reports. The root of "a name of 720k characters does not answer", filed in the previous round, is not in those three methods. It is in the per-character `+=` of `String::ToLowerCase`/`ToUpperCase`: under aubsan, 720000 characters take 130 seconds (release 27 ms, so only aubsan exposes it). Changed to "accumulate in one buffer, then build one `String`", and a length short-circuit was added to `FindPrimitiveKind`; the same input went **130484 ms → 58 ms** (`ForName` 76 ms, `GetPrimitiveClass` 0 ms). The semantics are unchanged (special casing, word-final sigma, and text containing NUL are all green). See §6.122.

**2026-10-30 (the silent dropped characters of `CharBuffer.read`: B157 filed, code not changed)**: release full suite **238 binaries / 236 passed / 0 failed / 2 skipped / 3608 tests** (the same as the previous round — this round only added one record). `CharBuffer::Read(ICharBuffer*, Integer&)` discards the answer of `target->Put(this)`. When it reads into a read-only buffer it still answers "read n", while Java is `ReadOnlyBufferException`; it also does not refuse "reading into itself". **But `Read` is not on `ICharBuffer.cdl`**, so a caller outside the library cannot reach it either (the same kind of empty shell as B124). Fixing it would have had neither a criterion nor a user — the version that added `Read` to the cdl was written and then withdrawn (adding one interface method means regenerating metadata and the generated files of every test directory, and rebuilding the whole tree. That is the size of a batch of its own, and whether this Java method should be public has to be settled first). After it was fixed, the code was withdrawn as it had been. The tree agrees with the previous round.

**2026-10-30 (the answer at each place after a format error, plus the atomicity of a list's addIfAbsent; `testFormatter` 18 → 19, `testCopyOnWrite` 12 → 13)**: release full suite **238 binaries / 236 passed / 0 failed / 2 skipped / 3608 tests** (previous 3606, **+2**); on the aubsan tree `testFormatter` 19/19, `testCopyOnWrite` 13/13, zero reports. Both batches **caught no defect**. They pin the contract: (1) `AFormatErrorIsAnsweredAndIsNotAnIoFailure` — after a format error, `GetIoException` is still 0 (the other half of the semantics that B156 split apart), and the formatter keeps working afterwards; (2) `OnlyOneOfManyThreadsAskingForTheSameThingIsToldItWentIn` — 8 threads, 100 times each, `AddIfAbsent` the same number, **exactly one** is told it went in, and the list has exactly 1 element (this is the reason the list exists when it is used as a set; previously only the `CCopyOnWriteArraySet` layer had this criterion).

**2026-10-30 (the decoder's small buffer, end to end, `testCharsetCoder` 23 → 24 tests)**: release full suite **238 binaries / 236 passed / 0 failed / 2 skipped / 3606 tests** (previous 3605, **+1**). Three U+1D11E decoded stretch by stretch with a buffer that "holds only one character at a time". Each stretch must either hand out one code point or report OVERFLOW. Joined together they must be three code points, and the input is read empty — this looks at B144's "a code point that does not fit is left with the decoder until next time" from the outside (measured, each step hands out exactly one code point, and the pending path was not triggered, written as it is in the test comment).

**2026-10-30 (B156 closed: a format error should be thrown, not kept; `testPrintWriter` 19 → 20 tests)**: release full suite **238 binaries / 236 passed / 0 failed / 2 skipped / 3605 tests** (previous 3604, **+1**); on the aubsan tree `testPrintWriter` 20/20, `testPrintStream` 22/22, zero sanitizer reports. `Formatter::Format` now splits by error code: the io family (`0x800103xx`) is still recorded in `mLastException`, and the format family (`0x800109xx`) is handed back as it is; the two overloads each of `PrintStream::Format` and `PrintWriter::Format` accordingly "record io as trouble, hand the format back". The criterion is one line each in `testPrintStream` and `testPrintWriter` (`format("%d", "x")` answers `E_ILLEGAL_FORMAT_CONVERSION_EXCEPTION` and `checkError()` is false, and the stream can still be used afterwards). **A pitfall stepped on while writing the test**: `args[0] = CoreUtils::Box(...)` double-frees (`operator[]` does not AddRef, while `~Array` does Release). ASan reports it in `AutoPtr::~AutoPtr`; changed to `args.Set(0, ...)` or to holding that `AutoPtr` oneself.

**2026-10-30 (B154 a read-only result buffer, B155 an empty array of PrintStream; `testCharsetCoder` 21 → 23, `testPrintStream` 21 → 22)**: release full suite **238 binaries / 236 passed / 0 failed / 2 skipped / 3604 tests** (previous 3603, **+1**; the other two tests were in the previous batch). B154: when `AsReadOnlyBuffer()` is handed in as the result of `Decode`/`Encode`/the two `Flush`, this library answered `NOERROR` while nothing landed. The four sites now ask `IsReadOnly` first and answer `E_READ_ONLY_BUFFER_EXCEPTION`. B155: `PrintStream::Print(Array<Char>)` and `Write(Array<Byte>)` treated an empty array as "empty text that writes nothing" and answered `NOERROR` (Java is NPE). `Println(Array<Char>)` also discarded `Print`'s answer and wrote the newline anyway. Also filed **B156** (a format error is kept by Formatter in `mLastException` rather than thrown, so `PrintStream::Format` answers NOERROR) as located and not yet fixed.

**2026-10-30 (B154: a read-only result buffer was treated as written into; also the supplementary plane of Writer, end to end; `testCharsetCoder` 21 → 23, `testOutputStreamWriter` 14 → 15)**: release full suite **238 binaries / 236 passed / 0 failed / 2 skipped / 3603 tests** (previous 3600, **+3**); on the aubsan tree `testCharsetCoder` **23/23**, zero reports. Fixed **B154**: when the buffer handed out by `AsReadOnlyBuffer()` is handed in as the result of `Decode`/`Encode`/the two `Flush`, this library answered `NOERROR` while not one byte landed (Java is `ReadOnlyBufferException`). The four entries ask `IsReadOnly` first and answer `E_READ_ONLY_BUFFER_EXCEPTION`. Also added the supplementary plane of `OutputStreamWriter`, end to end (one code point in a String, `Write(Integer)` character by character, eight writes in a row).

**2026-10-30 (empty, refusal, and the two-end walks of `ArrayDeque`, `testArrayDeque` 15 → 16 tests)**: release full suite **238 binaries / 236 passed / 0 failed / 2 skipped / 3600 tests** (previous 3599, **+1**). The things inside harmony's `ArrayDequeTest` that **the script table cannot ask** (on an empty queue, four "take a look" answer there is none, five "take one" answer `NoSuchElementException`; all five ways of putting in refuse null; `contains(null)` answers false; the two walks each start from one end; `removeFirstOccurrence`/`removeLastOccurrence` delete by value and answer "did not delete") were compared line by line against JDK 17. **Not one differed**.

**2026-10-30 (seventeen questions of `Thread`, and B153, `testThreadCli` 12 → 13 tests)**: release full suite **238 binaries / 236 passed / 0 failed / 2 skipped / 3599 tests** (previous 3598, **+1**); on the aubsan tree testThreadCli **13/13**, zero reports. Those of harmony's `ThreadTest` that can be asked were compared line by line against JDK 17 (the priority range and the two refusals, daemon before start and after start, `join(-1)`/`sleep(-1)`, `isAlive`/`getState`/`interrupt`+`isInterrupted` before start, the thread group and the number, `toString` containing the name, alive/TERMINATED after it has run). **Caught B153**: after a thread that has not started is `interrupt()`ed, the flag is gone (Java sets the flag on the Thread object). Fixed with `mInterruptedPending` plus handing it to the native thread at start.

**2026-10-30 (B152: the encoder dropped the remaining half of a character handed out in parts, `testCharsetCoder` 20 → 21 tests)**: release full suite **238 binaries / 236 passed / 0 failed / 2 skipped / 3598 tests** (previous 3597, **+1**). `EncodeLoop` also gained `endOfInput` (the same shape as the decode side of B149). The early return takes effect only when "it is not the end of the input", and `flush` passes `endOfInput`; the criterion uses "1/3/2-byte buffers used in turn, and joined together they must be exactly the whole encoding" plus "a 1-byte buffer finishes writing U+1D11E". Before the change the second half handed out only `f0`.

**2026-10-30 (the hash/fill/copyOf family of `Arrays`, `testArrays` 44 → 45 tests, B151 fixed)**: release full suite **238 binaries / 236 passed / 0 failed / 2 skipped / 3597 tests** (previous 3596, **+1**). Ten lines of hash (including 31*h+element wrapping at 32 bits, the high half of Long folded into the low half, NaN and -0.0, booleans 1231/1237), the window of `fill` and the two refusals, and long/short/zero/negative of `copyOf`, compared line by line against JDK 17; **the negative line caught a real defect**: `CopyOf` answered `E_ILLEGAL_ARGUMENT_EXCEPTION` while Java is `NegativeArraySizeException` (`copyOfRange` is the one that is IAE). Six sites changed together; one existing test was locking the old behavior, and it was changed to Java and written down.

**2026-10-30 (43 lines of ground truth for insert/replace/delete/search/capacity of `StringBuilder`, `testStringBuilder` 28 → 29 tests)**: release full suite **238 binaries / 236 passed / 0 failed / 2 skipped / 3596 tests** (previous 3595, **+1**). Those families inside harmony's `StringBuilderTest`/`StringBufferTest` (eleven overloads of `insert`, `replace`, `setCharAt`, `delete`/`deleteCharAt`, `indexOf`/`lastIndexOf` with and without a start, `reverse` (including the supplementary plane), `ensureCapacity`, `trimToSize`, `capacity`) were compared line by line against the answers of the local JDK 17. **Not one differed** — this family was already right. This test pins them.

**2026-10-30 (B150: a half character at the end was quietly dropped by the reader, `testInputStreamReader` 7 → 8 tests)**: release full suite **238 binaries / 236 passed / 0 failed / 2 skipped / 3595 tests** (previous 3594, **+1**: `testInputStreamReader` 7 → 8). The early return of `DecodeLoop` takes effect only when "it is not the end of the input". At `endOfInput` ICU is asked anyway, so the half it accepted last time is handed out as malformed and written as U+FFFD by REPLACE. Criterion `AHalfCharAtTheEndIsReplaced` (`abc` + `e4 b8` must read out `abc\uFFFD`). Before the change only 3 characters were read. `testCharsetCoder` also went from 19 to 20. That one is counted on the B149 line.

**2026-10-30 (B149: a half character at the end was treated as "waiting", `testCharsetCoder` 19 → 20 tests)**: release full suite **238 binaries / 236 passed / 0 failed / 2 skipped / 3594 tests** (previous 3593, **+1**). `endOfInput` is passed from the base class into `DecodeLoop`, ICU accepts it as `flush`, and `U_TRUNCATED_CHAR_FOUND` answers malformed; `ShouldCodecThrow` was changed together to "none of the four results throws". Otherwise the "input ended" trip throws the malformed bytes as an exception. Criterion `WhatAResultSaysAboutItself` (the ten questions of CoderResult asked in one go, including a three-byte half at the end answering `MALFORMED[2]`).

**2026-10-30 (B144 closed: the supplementary plane was truncated to 16 bits at the ICU layer, `testCharsetCoder` 18 → 19 tests)**: release full suite **238 binaries / 236 passed / 0 failed / 2 skipped / 3593 tests** (previous 3592, **+1**); on the aubsan tree `testCharsetCoder` **19/19**, `testInputStreamReader` **7/7**, `testCString` **20/20**, `testCharset` **18/18**, zero sanitizer reports. Both the decode direction and the encode direction were changed (code unit ↔ code point). Also, a code point that does not fit is left with the decoder until next time, and the convenience-decode loop takes one more step when the bytes have been read to the end. **Two existing expectations were changed** (U+1F600 of `inputstreamreader` changed from two surrogates to one code point, and "what does not fit stays in the input" of `SteppingThroughADecode…` changed to "stays in the decoder"), disclosed.

**2026-10-30 (`Thread::SetName("")`: an empty name was treated as no name, `testThreadCli` 11 → 12 tests)**: release full suite **238 binaries / 236 passed / 0 failed / 2 skipped / 3592 tests** (previous 3591, **+1**). Fixed **B148**: the criterion of `SetName` is `name.IsEmpty()`, which blocked an empty string together with a null — Java accepts an empty name, and `getName()` answers it back as it is. Only `setName(null)` is NPE; along the way the log that reported a boundary condition as ERROR was removed. Criterion `AnEmptyNameIsANameAndNothingIsNot`. Before the change the first sentence was red.

**2026-10-30 (the capacity of `StringBuilder`: what was asked was ignored, `testStringBuilder` 27 → 28 tests)**: release full suite **238 binaries / 236 passed / 0 failed / 2 skipped / 3591 tests** (previous 3590, **+1**). Fixed **B147**: the capacity-carrying constructors of both coclasses always opened at 16 and discarded the number the caller gave (`new StringBuilder(1000).capacity()` answered 16). A negative was not refused either. Criterion `WhatIsAskedForAsRoomIsWhatIsAnswered` (the three levels 0/5/1000 must all answer the original number back, the text is still empty and can still grow, and a negative answers `E_NEGATIVE_ARRAY_SIZE_EXCEPTION`). Before the change all three levels answered 16.

**2026-10-30 (`AbstractStringBuilder::SubSequence`: out of range was treated as empty, `testStringBuilder` 27 → 27 tests)**: release full suite **238 binaries / 236 passed / 0 failed / 2 skipped / 3590 tests** (previous 3589, **+1**). Fixed **B146**: `SubSequence` discarded `Substring`'s answer. `start > end`, a negative start, and an end past the text all answered "an empty sequence" instead of `StringIndexOutOfBoundsException` (the `CString` copy was already right. It is "the library disagrees with itself"). Criterion `ASubSequenceIsTheTailThatWasAskedForOrIsRefused` (three normal stretches + three empty ranges + four out of range). Before the change the same test was red on four lines.

**2026-10-30 (that site of `CharsetEncoder::CanEncode`, `testCharsetCoder` 17 → 18 tests)**: release full suite **238 binaries / 236 passed / 0 failed / 2 skipped / 3589 tests** (previous 3588, **+1**). Fixed **B145**: the private `CanEncode` used the "encoding in progress" error code as a boolean, so `canEncode` answered "can"; a null sequence was not checked for null either. Ground truth taken from Android's ojluni (JDK 17's `canEncode` answers true in any state, which differs from Android). The criterion and the mutations are in §6.110.

**2026-10-30 (the second half of `testCharsetCoder`: each charset's own samples, 13 → 17 tests)**: release full suite **238 binaries / 236 passed / 0 failed / 2 skipped / 3588 tests** (previous 3584, **+4**). The four tests move over the samples handed out by those concrete subclasses of harmony: the Cyrillic+CJK sample of UTF-8 (both the encode direction and the decode direction), the malformed sample of the same sample with `0xD8` in front (the three answers REPORT/IGNORE/REPLACE), **all 256 bytes** of ISO-8859-1 and US-ASCII, and the round trip of four UTF-16s. Along the way a gap that was not fixed was measured (**B144**: a character outside the basic plane is truncated to 16 bits at the ICU layer. Encode and decode are both wrong, and no error is reported). The fix and the criterion are written in known-issues. The test was withdrawn first, so the defect is not locked into an assertion.

**2026-10-30 (the step-by-step interface of the codecs: new directory `testCharsetCoder`, 13 tests)**: release full suite **238 binaries / 236 passed / 0 failed / 2 skipped / 3584 tests** (previous 3571, **+13**; the extra binary is the new directory). Added `CharBufferFactory` (`COM_PUBLIC`, the same approach as `ByteBufferFactory`) — without it, the family `Decode(bb, cb, eoi, r)` / `Encode(cb, bb, eoi, r)` / `Flush` cannot build even one character buffer from outside the library. Fixed B143: the four step-by-step entries did not check for null (passing an empty buffer in **segfaults**), and `IsLegalReplacement(empty array)` answered legal; also removed fifteen `Logger::E` of boundary conditions in `CharsetDecoder`/`CharsetEncoder`/`CoderResult`. The before-change check and 5 mutation groups are in §6.110.

**2026-10-30 (`java.util.Observable`: the three remaining questions, and B142)**: release full suite **237 binaries / 235 passed / 0 failed / 2 skipped / 3571 tests** (previous 3569, **+2**: `testObservable` 3 → **5 tests**); `testObservable` alone **5/5**. Fixed one real divergence — `NotifyObservers` read the field instead of asking `HasChanged()`. A subclass that overrides `hasChanged()` never received a single notification (Android's `// Android-changed` is for exactly this); along the way the `Logger::E` on `AddObserver(nullptr)` was removed (the boundary condition is already answered with an error code). Before-change check: swap `mChanged` back in, and the new test goes red in three places on the spot. See §6.109 and known-issues B142.

**2026-10-30 (the `java.nio.charset.Charset` batch: `testCharset` 2 → 18 tests)**: release full suite **237 binaries / 235 passed / 0 failed / 2 skipped / 3569 tests** (previous 3553, **+16**); `testCharset` alone **18/18**. After the aubsan tree was rebuilt, **17/17** (the last test added, `canEncode`/`contains`, was added after that aubsan run, and the aubsan tree was not rerun), zero sanitizer reports. Fixed three sites (B139, the convenience encode/decode was dead; B140, one name and two objects, and the registry contradicts itself; the UTF-16 half of B141). The five places the UTF-32 family differs from Java were filed and not changed; the before-change checks of the three changes and 7 mutation groups are in §6.108. This batch changed two **headers that are included from elsewhere** (`CharsetFactory.h` gained three static methods, `ThreadLocalCoders.h` was swapped for a declaration). `.cdl` was not touched, so it is a whole-tree build that does not clear generated files; the `COPY` of `CharsetFactory.h` is in `bin/target/<configuration>/inc`, and what the tests include is that copy (an old pitfall). After a header is changed, **the whole tree must be built** before it counts.

**2026-10-30 (continuing on B138: `entrySet().remove`, when the answer is not asked, reads a null)**: release full suite **237 binaries / 235 passed / 0 failed / 2 skipped / 3553 tests** (previous 3552, **+1**: `testTreeMap` 44 → **45 tests**). All three changes are in the view classes of `TreeMap.cpp`. The criterion is that test plus the existing 45 tests; the same round scanned the shape "optional out-parameter + early return" through `libcore/src` (23 of the same family, and only this one falls onto a null). The method and the conclusion are in the "third defect" section of §6.107.

**2026-10-30 (B136/B137: cutting the window's key set once more, and `keySet().remove(null)`)**: release full suite **237 binaries / 235 passed / 0 failed / 2 skipped / 3552 tests** (previous round 3551, **+1**: `testTreeMap` 43 → **44 tests**. The newly added test is the 1583 lines of §6.107); `testTreeMap` alone **44/44**, `testTreeSet` 20/20, `testHashMap` 63/63, `testLinkedHashMap` 26/26, `testCollections` 35/35 (these all walk `TreeMap`'s views). What these two sites fix is `KeySet` in `TreeMap.cpp`. What was changed is only the passing of ECode. The criterion outside `testTreeMap` is those lines of "`KeySet` is used from elsewhere". This batch did not touch `.cdl`, so it is a whole-tree build that does not clear generated files.

**2026-10-29, sixth round (`StringStatic::Class`: nine `valueOf` and two `copyValueOf`)**: release full suite
**237 binaries / 235 passed / 0 failed / 2 skipped / 3551 tests**; `testCString` **20/20**
(19 → 20). The aubsan tree likewise 20/20, zero reports. This batch added a **new interface** (`StringStatic::Class`).
The test directories of both trees have to regenerate `como.*.h`. The approach and the cost are in the last paragraph of §6.106.

**2026-10-29, fifth round (the array side: `ToCharArray` and two constructors)**: release full suite
**237 binaries / 235 passed / 0 failed / 2 skipped / 3550 tests**; `testCString` **19/19**
(18 → 19). Under the aubsan tree likewise 19/19, zero reports. This batch changed `.cdl` (`IString` gained one member,
`CString` gained two constructors), so both trees first deleted the files generated by cdlc in the test directories and then built the whole tree.

**2026-10-29, fourth round (`compareTo` and `hashCode` changed to Java's numbers)**: release full suite
**237 binaries / 235 passed / 0 failed / 2 skipped / 3549 tests**; `testCString` **18/18**
(17 → 18). Under the aubsan tree likewise 18/18, zero reports. `GetHashCode` is a site **the whole library uses**
(the buckets of `CHashMap`/`CHashSet`), so this round's full suite had to be run: **0 failed**.

**2026-10-29, third round (B131 closed: SpecialCasing and Final_Sigma)**: release full suite
**237 binaries / 235 passed / 0 failed / 2 skipped / 3548 tests**; the single target `testCString`
**17/17** (15 → 17), `testRuntimeString` **20/20**; after the aubsan tree was rebuilt both are full,
zero sanitizer reports. This batch changed only the runtime's `comostring.cpp` (the table + two functions).
`.cdl` was not touched, so it is a whole-tree build without clearing generated files.

**2026-10-29, second round (`IString` grew from 5 methods to 24)**: release full suite
**237 binaries / 235 passed / 0 failed / 2 skipped / 3546 tests**; the single target `testCString`
**15/15** (13 → 15: two ground-truth tables, 3969 lines + 8000 lines), `testRuntimeString` **20/20** (19 → 20);
after the aubsan tree was rebuilt, `testCString` **14/14**, zero sanitizer reports. This batch changed the public `.cdl`
(`IString.cdl` gained 17 members) and the semantics of `String::Replace`, so the full suite was run **with a build**,
and the `libcore.cpp` / `_cdlc_generated_all.*` generated by cdlc in the test directories were deleted before the build.

**2026-10-29 (the search family of `String` aligned to Java, and the assertions of `String2Test` moved over)**: release full suite
**237 binaries / 235 passed / 0 failed / 2 skipped / 3543 tests** (previous round 3533, +10: `testRuntimeString`
12 → **19 tests**. Rewriting one assertion of `testBugHuntCore` does not count as added); after the aubsan tree was rebuilt whole,
**237 / 235 / 0 / 2 / 3541 tests** — that run was before the last seven moved tests, so `testRuntimeString`
(19/19) and `testBugHuntCore` (52/52) were re-checked by running the two binaries alone, zero sanitizer reports.
What this round changed is the runtime's `String` (`como/runtime/type/comostring.*`), so both trees were run **with a build**.

**2026-10-28, fifth round (the criterion of `SecureRandom`, and the whole layer that is missing)**: release full suite
**237 binaries** (added `testSecureRandom`) / 235 passed / 0 failed / 2 skipped / 3533 tests —
the new binary is "PASSED, 0 tests". All six tests are `GTEST_SKIP` (the tree has no SecureRandom supplier;
see §8 item 0-1). The aubsan tree likewise built, likewise skipped the six, zero sanitizer reports.

**2026-10-28, fourth round (`toString` of the four atomic classes)**: release tree
**236 binaries / 234 passed / 0 failed / 2 skipped / 3533 tests** (previous round 3529, +4);
after the aubsan tree was rebuilt whole, **236 / 234 / 0 / 2 / 3538 tests**. Single targets:
`testAtomicIntegerArray` 9/9, `testAtomicLongArray` 9/9, `testAtomicReferenceArray` 8/8,
`testAtomicReference` 9/9, once on each tree, zero reports under aubsan.

**2026-10-28, third round (the Number side of the two adders)**: release tree
**236 binaries / 234 passed / 0 failed / 2 skipped / 3529 tests** (previous round 3527, +2, that is
`testLongAdder` 6 → 7 and `testDoubleAdder` 5 → 6); after the aubsan tree was rebuilt whole,
**236 / 234 / 0 / 2 / 3534 tests**. This batch changed the public `.cdl` (`CLongAdder`/`CDoubleAdder`
each serve one more `INumber`), so the full suite was run **with a build**.

**2026-10-28, second round (the two overloads of `scalb` + the 22 runs of `AtomicBoolean`)**: release tree
**236 binaries / 234 passed / 0 failed / 2 skipped / 3527 tests**; the aubsan tree likewise
**236 / 234 / 0 / 2 / 3532 tests**. Single targets: `testMath` **24/24** (23 → 24, §6.98),
`testAtomicBoolean` **12/12** (11 → 12, §6.99), run once on each tree, zero reports under aubsan.
Both batches changed the public `.cdl` (`MathClass.cdl` gained two `Scalb`), so both full suites were run **with a build**.

**2026-10-28 (this round: verify first, then add the three float neighbors of `Math`, and fix an overflow)**:

| Run | Result |
|---|---|
| release full suite (before the change) | 236 binaries / 234 passed / 0 failed / 2 skipped / **3523** tests |
| release full suite (after the change) | 236 binaries / 233 passed / **1 failed** / 2 skipped / 3524 tests |
| aubsan full suite (after the whole tree was rebuilt, final code) | 236 binaries / 234 passed / **0 failed** / 2 skipped / **3530** tests |
| single target | `testMath` **23/23** (21 → 22 → 23) |

That one failed is the eventfd-count flake of `bug_hunting/zeromq` (10 passed / 2 failed.
Run alone with `--gtest_filter='ZeroMQSocket.*'` three times, all 2/2 passing), unrelated to this batch.

The changes touch the public `.cdl` (three members appended at the end of `MathClass.cdl`) and the public header `Math.h`,
so **all of them are full suites run with a build**, not `-s`. After `.cdl` is changed, both the release tree and the aubsan tree
have to delete the `libcore.cpp` / `_cdlc_generated_all.*` generated by cdlc in the test directories that use it
before building. Otherwise it is an ABI mismatch — the aubsan tree this round was broken exactly this way. See the first paragraph of §6.97.

**The "COMO tests" column of §3 takes the numbers here as authority. That column itself lags.** A few places were checked on 2026-10-24:
`CFile` is written 15, actually 17; `CStringBuilder` is written 13, actually 25 (`grep -c '^TEST('` under the `stringbuilder` directory);
`CDate` is written 15, actually 16; `CGregorianCalendar` is written 19, actually
`testCalendar` 37 (that directory holds the tests of both the `Calendar` and the `GregorianCalendar` families,
and they cannot be split by class name). Counting directory by directory is fastest. Do not trust the numbers in that table:
`for d in $(find test/libcore -name main.cpp); do …` plus the target name (see the pitfall at the end of §5.30 —
a directory name is not a target name).

**2026-10-25 (after the same batch: the calendar's time zone, `IOs::Readlink`, the fuzzer budget)**:
release 228 binaries / 226 passed / 0 failed / 2 skipped / **3297 tests**;
aubsan 228 / 226 / 0 / 2 / **3302 tests** (both trees 0 failed).
Single targets: testCalendar 37/37 (the same under all four values of `TZ`), testTimeZone 13/13, testHashMap 63/63.

**2026-10-24 (those batches of the semaphore, the phaser, files, unsigned wrappers / getInteger, and the nine CompareTo)**:
228 binaries / 226 passed / 0 failed / 2 skipped / **3297** tests.
Single targets: testSemaphore 15/15, testPhaser 17/17, testFile 17/17, testInteger 27/27,
testLong 22/22, testCChar 4/4, testCString 8/8, testBoolean 11/11, testByte 17/17,
testShort 16/16, testFloat 19/19, testDouble 19/19, testHashMap 63/63.
**Stress test (release tree, 300 s, 8 threads, including RPC) PASS**: iter 4.87M, local 14.93 million fail 0,
rpc 22.44 million fail 0, reflection 168 million fail 0, component create/release 2437396/2437388,
core 26.81 million fail 0, rpc objects 2780068/2780066, svcRecycle 152 thousand, crashes/timeouts/errors all 0;
client RSS 38728→43636 KB (+12.7%, pre-existing allocator fragmentation, Possible memory leak judged NO),
threads 6→6, fd 27→27, socket 2→2; server RSS 11252→11416 KB, threads 6→6, fd 30→30.
Once during the stress test, `NativeMonitor: waited 3000 ms ... held by thread 5 (waiters 3)` and
`NativeThreadList: No such thread id for suspend: 10` appeared, and afterwards it ran to the end as usual (a pre-existing orphan-check log,
not introduced by this batch).

**2026-10-13 (this round, the batch that advanced jsr166 directory by directory)**: 194 binaries / 192 passed /
0 failed / 2 skipped / **2701** tests (this round +19: random 7→13, stringtokenizer 7→12, treemap 34→42. The previous round was 2682, and the one before that 2600)

**2026-10-13 (the jsr166 batch, an earlier round)**: 194 binaries / 192 passed /
0 failed / 2 skipped / **2682** tests (that round +82: concurrentlinkedqueue 17→34 —
17 tests migrated from jsr166 `ConcurrentLinkedQueueTest`; concurrenthashmap 30→45 —
13 tests migrated from jsr166 `ConcurrentHashMapTest`, 2 tests a defect regression of this round;
atomicinteger 14→19, atomiclong 13→18, atomicboolean 7→10 — each migrated from
jsr166's `AtomicIntegerTest` / `AtomicLongTest` / `AtomicBooleanTest`;
linkedlist 27→64 — 37 tests migrated from jsr166 `LinkedListTest`.
Per-class status is in `docs/libcore/jsr166_tests_migration.md`.
The 5 defects that were fixed are all in `libcore/src/como/util/concurrent/ConcurrentHashMap.cpp`.
The before-change check is in `jsr166_tests_migration.md` §6.

The previous round: 193 binaries / 191 passed / 0 failed / 2 skipped / **2600** tests (+92: arraylist 16→33 — 16 tests migrated from ArrayListTest, 1 test a
RemoveRange regression written here; hashtable 15→21; linkedhashmap 18→22; hashmap 20→29;
collections 8→10; treemap 33→34; file 6→11 — 4 tests migrated from FileTest, 1 test a leak regression written here;
vector 16→19 — 3 tests migrated from the toString of VectorTest; stringbuilder 8→13,
float and double each 18→19 — the previous round's 7 tests are at these three places; file 11→15 — this round's 4 tests;
bitset 17→27 — this round's 10 tests, all green; bufferedreader 0→8 — this round's 8 tests; properties 21→31 — this round's two batches, 10 tests in all; concurrentlinkedqueue 12→17 — this round's 5 tests, the first time for jsr166).
Single targets were also run:
testVector 19/19 (including the previous rounds' 3 tests),
testStringBuilder 13/13 (including the previous round's 5 tests), testFloat 19/19, testDouble 19/19,
testFile 15/15 (including the previous rounds' 5 tests and the previous round's 4 tests),
testBitSet 27/27 (including this round's 10 tests), testBufferedReader 8/8 (a directory newly created this round), testProperties 26/26 (including this round's 5 tests)
(1 test from previous rounds each), testStringBuffer 10/10,
testArrayList 33/33, testHashtable 35/35,
testTreeMap 42/42 (another round, +8 tests), testTreeSet 19/19, testFile 11/11 (including this round's 5 tests),
testLinkedHashMap 22/22, testHashMap 60/60 (including this round's 9 tests),
testLinkedHashMap 22/22, testHashMap 60/60 (including this round's 9 tests),
testCollections 10/10 (including this round's 2 tests), testCharset 1/1 (used that factory),
testTreeMap 42/42, testVector 16/16, testRandom 13/13, testStringTokenizer 12/12, testLinkedList 64/64 (including this round's 37 tests), testConcurrentLinkedQueue 34/34, testConcurrentHashMap 45/45, testAtomicInteger 19/19, testAtomicLong 18/18, testAtomicBoolean 10/10, testThreadLocal 5/5,
testBugHuntCollections 25/25, testBugHuntStateful 7/7.

The round before that (before this round's ArrayList batch): 193 binaries / 191 passed / 0 failed /
2 skipped / **2526** tests; the round before that, **2509** tests
(the round before that 2504, +31 tests: boolean 4→9, float 11→18, double 12→18,
integer 18→22, long 13→17, byte 11→14, short 11→13).

**A pitfall when counting tests (stepped on this round)**: in a tree with ZMQ enabled, the runtime's worker threads write
DEBUG logs to stdout, and they break the gtest line `[==========] Running N tests` in the middle — this round
the summary line of `testBugHuntRpcProto` therefore could not be matched. Drawing the total from the log gives 2426, 13 short of the real
number. **That item is actually 13 RUN / 13 OK / 0 failed** (`grep -c '\[ RUN'`, `'\[ *OK *\]'`).
When comparing totals, if some ZMQ-related binary has dropped, check it once by these two counts first. Do not treat it as a regression.

**2026-10-15 (the twenty-second batch, CURI)**: 223 binaries / 221 passed / 0 failed /
2 skipped / **2989** tests (this round +8: uri 13→21. The previous round was 2981, and the one before that 2967).
testURI 21/21.
**2026-10-15 (the twenty-third batch, CMessageFormat)**: 223 binaries / 221 passed / 0 failed / 2 skipped / **2998** tests (this round +9: messageformat 22→31. The previous round was 2989). testMessageFormat 31/31 (previous round 22).
**2026-10-15 (the twenty-fourth batch, CUUID)**: 223 binaries / 221 passed / 0 failed / 2 skipped / **3006** tests (this round +8: uuid 12→19, testBugHuntUUID 7→8. The previous round was 2998). testUUID 19/19 (previous round 12).
**2026-10-15 (the twenty-fifth batch, CVector)**: 223 binaries / 221 passed / 0 failed / 2 skipped / **3013** tests (this round +7: vector 19→26. The previous round was 3006). testVector 26/26 (previous round 19).
**2026-10-15 (the twenty-sixth batch, CChoiceFormat)**: 223 binaries / 221 passed / 0 failed / 2 skipped / **3021** tests (this round +8: choiceformat 11→19. The previous round was 3013). testChoiceFormat 19/19 (previous round 11).
**2026-10-15 (the twenty-seventh batch, CProperties)**: 223 binaries / 221 passed / 0 failed / 2 skipped / **3034** tests (this round +13: properties 31→44. The previous round was 3021). testProperties 44/44 (previous round 31).
**2026-10-15 (the twenty-eighth batch, CPrintStream)**: 223 binaries / 221 passed / 0 failed / 2 skipped / **3039** tests (this round +5: printstream 16→21. The previous round was 3034). testPrintStream 21/21 (previous round 16).
**2026-10-15 (the twenty-ninth batch, CPrintWriter)**: 223 binaries / 221 passed / 0 failed / 2 skipped / **3046** tests (this round +7: printwriter 12→19. The previous round was 3039). testPrintWriter 19/19 (previous round 12)
**2026-10-15 (the thirtieth batch, CDate and CStack)**: 223 binaries / 221 passed / 0 failed / 2 skipped / **3053** tests (this round +7: date 9→15, stack 11→12. The previous round was 3046). testDate 15/15 (previous round 9), testStack 12/12 (previous round 11)
**2026-10-16 (the thirty-first batch, CSimpleTimeZone)**: 223 binaries / 221 passed / 0 failed /
**2026-10-16 (the thirty-second batch, CGregorianCalendar)**: 223 binaries / 221 passed /
0 failed / 2 skipped / **3056** tests (this round +1: gregoriancalendar 19→20. The previous round was 3055).
testGregorianCalendar 20/20 (previous round 19). No defect caught this round.
2 skipped / **3055** tests (this round +2: simpletimezone 6→8. The previous round was 3053).
testSimpleTimeZone 8/8 (previous round 6)

**2026-10-16 (the thirty-third batch, CArrayList)**: 223 binaries / 221 passed /
0 failed / 2 skipped / **3057** tests (this round +1: arraylist 33→34. The previous round was 3056).
testArrayList 34/34 (previous round 33). Two sites fixed. See §5.28; 12 mutation groups, all turned red.

**2026-10-16 (the thirty-fourth batch, CTreeSet)**: 223 binaries / 221 passed /
0 failed / 2 skipped / **3058** tests (this round +1: treeset 19→20. Previous round 3057).
testTreeSet 20/20 (previous round 19). Two sites fixed. See §5.29; 8 existing assertions were changed
(the eight TreeMapNullKey tests of nullprobe). The reason has been disclosed.

**2026-10-16 (the thirty-fifth batch, CTreeMap)**: 223 binaries / 221 passed /
0 failed / 2 skipped / **3059** tests (this round +1: treemap 42→43. Previous round 3058).
testTreeMap 43/43 (previous round 42). **No defect caught**: 8578 lines of ground truth identical, line by line.
See §6.16; 14 mutation groups, all turned red.

**2026-10-16 (the thirty-sixth batch, CHashSet)**: 223 binaries / 221 passed /
0 failed / 2 skipped / **3060** tests (this round +1: hashset 18→19. Previous round 3059).
testHashSet 19/19 (previous round 18). **No defect caught**: 2686 lines of ground truth identical, line by line.
See §6.17; 13 mutation groups, 10 turned red, 3 equivalent (explained line by line).

**2026-10-16 (the thirty-seventh batch, CHashMap)**: 223 binaries / 221 passed /
0 failed / 2 skipped / **3061** tests (this round +1: hashmap 60→61. Previous round 3060).
testHashMap 61/61 (previous round 60). **No defect caught**: 3640 lines of ground truth identical, line by line.
See §6.18; 15 mutation groups, 12 turned red, 3 anchors written wrong (explained).
Also: the three single-line ifs of the thirty-fourth / thirty-fifth / thirty-sixth batches were given braces together (4de350c2, bc9f5c49).

**2026-11-01 (the mapping tables of GB18030 and the encode direction closed out, `testCharsetCoder` 24 → 28 tests, see §6.138)**: release full suite **240 binaries / 238 passed / 0 failed / 2 skipped / 3679 tests** (the same-day baseline before this batch was 3675 tests; +4 is exactly these four tests; that run also verified HEAD was all green). No defect caught; 4 mutation groups, all turned red, and restoring the baseline is all green. Single targets: testCharsetCoder 28/28, testCharset 24/24, testInputStreamReader 8/8, testCodingErrorAction 3/3.

**2026-11-01 (the `testImpl*` family: the hooks pinned, `testCharsetCoder` 28 → 30 tests, see §6.139)**: release full suite **240 binaries / 238 passed / 0 failed / 2 skipped / 3681 tests** (+2, the new tests). 5 mutation groups, all turned red, and restoring the baseline is all green. **Once in the middle the full suite was falsely red, and it has to be filed**: after `libcore/inc/como/io/CMakeLists.txt` was changed (three headers deployed), `make testCharsetCoder` was run in a **shell that did not have `RPC_OVER_ZeroMQ_SUPPORT_Enable`**. When cmake reconfigured, it took ZeroMQ out of the build. comort.so lost `CzmqProxy`. That round the rpc/zeromq stretch of the full suite, 10 binaries, was all red (symptoms: `testRPCZmqSrv did not come up` + `undefined symbol: CzmqProxy`, build-target count 245 → 231). After `cmake .` + `make comort` again with the environment, a rerun was all green. **A hand-run make after any CMakeLists is changed must export those two environment variables first** (the old pitfall, stepped on for the third time).
**2026-11-01 (constructor-parameter checks and B174, `testCharsetCoder` 30 → 32 tests, see §6.140)**: release full suite **240 binaries / 238 passed / 0 failed / 2 skipped / 3683 tests** (+2, the new tests). Fixed B174 (a segmentation fault constructing an encoder of a null charset + the comma form in which ReplaceWith drops the answer); 4 mutation groups red, one equivalent (the encoder's upper bound: the len>max layer of ReplaceWith catches it, "there is another layer underneath", the fifth time). Same family: testCharset 24/24, testInputStreamReader 8/8, testCodingErrorAction 3/3.
**2026-11-01 (the stepwise unmappable three levels, malfunction, and breaking off in the middle, `testCharsetCoder` 32 → 35 tests, see §6.141)**: release full suite **240 binaries / 238 passed / 0 failed / 2 skipped / 3686 tests** (+3, the new tests). The implementation was not changed; 3 mutation groups, all turned red (one was green first and turned red only after the lazy half-stretch was added. The lesson is recorded in §6.141). A pitfall of the test itself: String has no operator==. After an implicit conversion to const char* it is a pointer comparison that is constantly false. Use Equals throughout.
**2026-11-01 (the other half of the illegal-state family: the facade can be called from any state, `testCharsetCoder` 35 → 37 tests, see §6.142)**: release full suite **240 binaries / 238 passed / 0 failed / 2 skipped / 3688 tests** (+2, the new tests). The implementation was not changed; the stepwise half is already covered by existing tests (filed as it is). This batch adds the facade, and what comes after the facade. 3 mutation groups, all turned red, and restoring the baseline is all green.
**2026-11-01 (the three questions of MappedByteBuffer had never been asked, new directory `testMappedByteBuffer`, 3 tests, see §6.143)**: release full suite **241 binaries / 239 passed / 0 failed / 2 skipped / 3691 tests** (+1 binary +3 tests). The implementation was not changed; 3 mutation groups red, one equivalent (taking msync out is invisible inside the process — the page cache pread walks and the dirty page of MAP_SHARED are the same page, filed as it is). The three headers Buffer.h / ByteBuffer.h / MappedByteBuffer.h were added to the deploy list.
**2026-11-01 (the buffer family and the channel family registered by name, main list §7.18)**: documentation only. The 60 buffer-related files under the java/nio root (9 main classes + 51 variants) and the 21 files of channels/ were each given a destination; previously there were only coverage decisions scattered in §6.34/§6.35/§6.42, with no registration by name. Checked that every test of testTypedBuffers asks once across each of the seven types with RUN_EACH_KIND.
**2026-11-01 (aubsan full-suite re-check)**: aubsan tree **241 binaries / 239 passed / 0 failed / 2 skipped / 3696 tests**, zero sanitizer reports; testCharsetCoder 37/37, testMappedByteBuffer 3/3, testNumberFormat 5, testCurrency 5, testSecureRandom 0 tests (by design, six GTEST_SKIP). **The first aubsan round collected only 236 binaries** (five new directories were missed) — at collection time cmake still held the old state, and a rerun healed it; later, if a first run on the aubsan tree shows "a new directory did not enter the suite", rerun once before investigating.
**2026-11-01 (read and write added on the channel side: IFileChannel grew from 1 method to 10, new directory testFileChannel, 6 tests, see §6.144)**: release full suite **242 binaries / 240 passed / 0 failed / 2 skipped / 3697 tests** (+1 binary +6 tests); aubsan testFileChannel 6/6, zero reports; after the new coclass was added, testLlmDevice 16/16. 6 mutation groups, all turned red, and restoring the baseline is all green. Ground truth is the JDK 17 probes (FC140/FC140b). Twelve questions match line by line (EOF answers -1, no room answers 0, positioned read and write do not move the position, truncate clamps the position, append writes at the end, ISE after close, read-only/write-only UOE).
**2026-11-01 (the supplier layer of SecureRandom, §8.0-1 closed, testSecureRandom 0 → 9 tests, see §6.145)**: release full suite **242 binaries / 240 passed / 0 failed / 2 skipped / 3706 tests** (the six contracts that had been GTEST_SKIP all along turned into hard assertions, and three were added, +9); aubsan testSecureRandom 9/9, zero reports. **Fuzz caught B175 on the spot** (GenerateSeed(INT_MAX) allocates 2 GB and sticks → a 16 MiB cap answers E_OUT_OF_MEMORY_ERROR). testBugHuntLibcoreArgs, 6120 calls, 0 FAULT; **aubsan caught one more stack overrun of the new code itself** (a 32-byte buffer in the constructor writing a 20-byte digest; changed to 40 bytes). 4 mutation groups, all turned red.
**2026-11-01 (§8.2 closed: the embedded NUL of String had already been fixed on the evening of 2026-10-25; re-checked this round)**: documentation only. `testCString` 21/21 and `testStringBuilder` 29/29 were rerun and confirmed; the "two boundaries that remained" in the list (a first byte of NUL, GetChar stopping on NUL) were measured and no longer exist — ten judgments go by `p < end`, `IsEmpty` is "first byte NUL and zero bytes", and `GetChar`/`Substring`/`IndexOf`/`Equals`/`HashCode`/`Replace` all go by the byte count; the three `testCString` tests that pin it, and the builder's `SetLength` test, were all listed into §8.2.
**2026-11-01 (close-out: aubsan full-suite re-check)**: aubsan tree **241 binaries / 239 passed / 0 failed / 2 skipped / 3705 tests**, zero sanitizer reports (the suite's criterion counts an Asan report as a failure, so 0 failed means clean); testFileChannel 6/6, testSecureRandom 9/9, testBugHuntLibcoreArgs 6120 calls, 0 FAULT. The two trees differ by 1 binary, a pre-existing aubsan difference (the test/compiler family lacks lib/gtest.a in the assay tree).
**2026-11-01 (the parameters of the codec constructors, and B176, testCharsetCoder 37 → 39 tests, see §6.146)**: release full suite **242 binaries / 240 passed / 0 failed / 2 skipped / 3708 tests** (+2); aubsan testCharsetCoder 39/39, zero reports. **B176**: both sides' constructors lacked Java's "refuse when average is greater than max" (`new CharsetDecoder(cs,3,1)` Java answers IAE; this side accepted it). One check was added to each; 4 mutation groups red (two of them are the before-change check). A decoder accepting an empty charset, an encoder refusing an empty charset (the B174 path), and the five groups of parameters all entered the tests.
**2026-11-01 (two tests of a read-only output buffer, testCharsetCoder 39 → 41 tests, see §6.147)**: release full suite **242 binaries / 240 passed / 0 failed / 2 skipped / 3710 tests** (+2); aubsan testCharsetCoder 41/41, zero reports. The two kinds of remainder in §7.17 are cleared from here (mapping tables §6.138/§6.143, testImpl* §6.139, constructor parameters §6.146, read-only output buffer §6.147); what remains is the four that require CharsetProvider registration (§7.16) and "an input of half a character" (already covered by the malformed family). 4 mutation groups red.
**2026-11-01 (the hand-built half of isRegistered, testCharset 24 → 25 tests, see §6.148)**: release full suite **242 binaries / 240 passed / 0 failed / 2 skipped / 3711 tests** (+1); aubsan testCharset 25/25, zero reports. **The account of §7.16 is split in half**: the four that really use SettableCharsetProvider (the `*NormalProvider` family) still need a replaceable provider lookup, and are left as they are; testIsRegistered and testRegisteredCharsets, which were counted in at the time, **do not want a provider** (ojluni's isRegistered is the X-/x- prefix rule, Charset.java:743). The registry half was already covered by WhatBeginsWithAnXIsNotRegistered. This round adds the hand-built half. The implementation was not changed, and no provider layer was introduced.
**2026-11-01 (close-out: a 5-minute stress test PASS + one audit lesson)**: release tree `runStressTest.sh --duration 300` → **PASS**: iter 2.85 million, local/rpc/refl/core/rt all fail 0 (rpc 7.43 million + later accumulation), objects paired off, threads 14–22, fd 42–50 (not monotonic), RSS 34.1→36.0 MB (warmup, then flat), server RSS +72 KB. **Audit lesson (important, so the work is not repeated)**: this round reran the audit of "a coclass never named by a test". `CFDBigInteger` was listed as "no test", so I redid it against a larger 195-line ground-truth table — on landing it was found that **`test/libcore/como/misc/fdbiginteger` had long existed** (`6caa9682`, 30 tests + a 58-line run table, visible at a glance with `git ls-files`). The audit misjudged because the test writes `FDBigInteger::` and not `CFDBigInteger`. **Lesson: a naming audit has to scan both forms, "the class name of the implementation" and "the spelling in the test", and before landing, `git ls-files` first to see whether the directory already exists; do not trust one grep.** That batch landed no change (the files were restored clean).
**2026-11-01 (the charset provider layer, and B177, testCharset 25 → 29 tests, see §6.149)**: release full suite **242 binaries / 240 passed / 0 failed / 2 skipped / 3715 tests** (+4); aubsan testCharset 29/29, zero reports. **Two nullptr stubs were filled in**: `ServiceLoader::Load` (a new implementation: a registry + a loader + an iterator, and it must also implement `IIterable` — `Charset` takes the iterator by `IIterable::Probe`) and **B177** `ASCIICaseInsensitiveComparator::GetCASE_INSENSITIVE_ORDER` (the table was therefore case-sensitive. Changed to delegate to the existing implementation of `StringUtils`, and another copy was not written). 5 mutation groups red (including the before-change check). **One bug of our own, filed**: the first version of the comparator used a static raw pointer. After the first map is destroyed it dangles — green when run alone, a segmentation fault when the two tests are run in a row. The four `*NormalProvider` tests of §7.16 have all landed from here.
**2026-11-01 (ServiceLoader's own contract, new directory testServiceLoader, 5 tests, see §6.150)**: release full suite **243 binaries / 241 passed / 0 failed / 2 skipped / 3720 tests** (+1 binary +5 tests); aubsan testServiceLoader 5/5, zero reports. 3 mutation groups red (the third group's first version was green — no test provided the same implementation twice. It turned red after one assertion was added). **The suite script fixed one exclusion that was too wide**: `*/service*` skips an ordinary test under the `serviceloader` directory as if it were a server (the first round's 242 binaries did not include it). Tightened to `*/service*/test*Srv*`.
**2026-11-01 (a channel's position / size / limited capacity / read-only force, and IsOpen added; testFileChannel 6 → 9 tests, see §6.151)**: release full suite **243 binaries / 241 passed / 0 failed / 2 skipped / 3723 tests** (+3); aubsan testFileChannel 9/9, zero reports. **Java's `isOpen` contract was added** (the 11th method of `IFileChannel`. After close it answers false rather than refusing; cdl 0.2.0 → 0.3.0). Ground truth, the JDK 17 probes FC141/FC141b, matches line by line. One test semantic written into a comment: the channel position starts where the descriptor was standing at the time (after a raw write seeds it, lseek back to 0 first). 4 mutation groups red. **The channel stretch of §7.18 was corrected at the same time**: the channel family is actually 36 files (the 21 originally written was an undercount). By sub-family, the reasons locking / transfer / map / socket / selector / exception-shape are each not migrated were listed.
**2026-11-01 (the three forms of taking SecureRandom by name, testSecureRandom 9 → 12 tests, see §6.152)**: release full suite **243 binaries / 241 passed / 0 failed / 2 skipped / 3726 tests** (+3); aubsan testSecureRandom 12/12, zero reports. Before the provider layer landed, the three forms could not answer at all. This batch asks for the first time: build by name (each time is a new one, and the two runs differ), by supplier name and by object (the provider that comes back is the one that was given in), and the five refusals are uniformly `E_NULL_POINTER_EXCEPTION` (**judged by the written contract `SecureRandomClass.cdl` already has, not guessed from Java's exception names**). **Deploy filled in**: `SecureRandom.h` had never been deployed, and there was no security deploy target. A new `libcore/inc/como/security/CMakeLists.txt` was created, and the `como/util/Random.h` it depends on was added to the util list. 3 mutation groups red.

**2026-11-01 (Map on the channel side: a file's read and write mapped into memory; testFileChannel 9 → 14 tests, see §6.153)**: release full suite **243 binaries / 241 passed / 0 failed / 2 skipped / 3731 tests** (+5); aubsan testFileChannel 14/14, zero reports. The 10 `test_map_*` methods of `FileChannelTest` had previously been recorded as "mapping goes through CDirectByteBuffer". In fact **the step of mapping from the channel had never been implemented** (IFileChannel has no Map). Added `Map(mode, position, size)` (cdl 0.4.0, three modes in Java's MapMode order). mmap is page-aligned, and a non-zero position is handed to CDirectByteBuffer (it computes the in-page offset from the address itself). Five refusals follow Java and the existing agreement. 3 mutation groups red. Two places recorded as they are: the read/write byte face is on IByteBuffer; this side does not munmap when the buffer is released (no cleaner). The part of `FileChannelTest` that can land on the face already implemented is asked through from here. What remains is locking 15 / transfer 23 / the socket and selector family.
**2026-11-01 (file locks: IFileLock and the channel's four lock questions; testFileChannel 14 → 19 tests, see §6.154)**: release full suite **243 binaries / 241 passed / 0 failed / 2 skipped / 3736 tests** (+5); aubsan testFileChannel 19/19, zero reports. A new interface `IFileLock` (`Unlock` corresponds to Java's release — on this side `Release` is already taken by the reference count, and the comment says so) and `Lock`/`Lock(pos,size,shared)`/`TryLock` in two forms; the implementation goes through fcntl plus an in-process lock table (keyed by `(st_dev,st_ino)`). Overlap and an exclusive conflict break with `E_ILLEGAL_STATE_EXCEPTION`. Two shared locks can coexist. TryLock answers empty when it hits another process; closing the channel drops the locks that are its own (`IsValid` was changed to look the table up — the first version looked only at the flag, and after close it still answered true, and one test went red). 3 mutation groups red. The locking line of §7.18 was updated at the same time to migrated (`IFileChannel` counted at 16 methods).
**2026-11-01 (transfer between channels, TransferTo/TransferFrom; testFileChannel 19 → 23 tests, see §6.155)**: release full suite **243 binaries / 241 passed / 0 failed / 2 skipped / 3740 tests** (+4); aubsan testFileChannel 23/23, zero reports. Java's two questions take WritableByteChannel/ReadableByteChannel. This tree has only one kind of channel, so the parameters were changed to take `IFileChannel` (the contract writes this adaptation down); the semantics follow Java's file-to-file: which of the source/target positions moves and which does not, a partial move of the tail and 0, five refusals. 3 mutation groups red (the first group was green in the first round — the test lacked the assertion "the target position is not 0". It turned red only after that was added). **A tool pitfall, filed**: after a public .cdl is changed, the generated headers of a test directory are not regenerated automatically. Running cdlc once by hand is enough; running the full suite is not affected. The part of `FileChannelTest` that can land on the face of these 18 methods is fully migrated from here. What remains is only the socket/selector family and the exception-shape classes.
**2026-11-01 (a blocking SocketChannel: the first block of the socket family; new directory testSocketChannel, 5 tests, see §6.156)**: release full suite **244 binaries / 242 passed / 0 failed / 2 skipped / 3745 tests** (+1 binary +5 tests); aubsan testSocketChannel 5/5, zero reports. The foundation (IoBridge's Socket/Bind/Connect/Read/Write/GetLocalInetSocketAddress) was already there. What was missing was the channel layer; this batch adds `ISocketChannel` + a coclass (Connect/IsConnected/GetLocalSocketAddress/Read/Write/Close/IsOpen). **One place where the order was corrected against ground truth**: ojluni's read/write checks the buffer for null first and then the state. The first version had it backwards, and the test went red on the spot. 3 mutation groups red. **The old pitfall, the fourth time (filed)**: in some shell that did not have `RPC_OVER_ZeroMQ_SUPPORT_Enable`, CMakeLists was changed (registering `_como_io_CSocketChannel.cpp`). cmake reconfigured and took ZeroMQ out. One round of the full suite, the rpc/zeromq stretch, 10 binaries, was falsely red; after `cmake .` + `make comort` again with the environment, a rerun was all green. **The first make after any CMakeLists is changed must be run in a shell that has those two environment variables.**
**2026-11-01 (ServerSocketChannel; testSocketChannel 5 → 8 tests, see §6.157)**: release full suite **244 binaries / 242 passed / 0 failed / 2 skipped / 3748 tests** (+3); aubsan testSocketChannel 8/8, zero reports. `Bind` goes through "bind and Listen" (Java does so; the first version omitted Listen, and two tests went red); `Accept` goes through `Os::Accept` and hands the connection over to `SocketChannel` to take in (a new internal entry, Adopt) — what comes back is an already-connected stream channel, and it can send and receive directly; when not bound, `GetLocalSocketAddress` answers empty. Accept without a bind → ISE (NotYetBoundException). Bind again when already bound → ISE (AlreadyBoundException). 3 mutation groups red. **The tool pitfall, the second time**: after a new interface is added to a test directory, the generated headers are not regenerated automatically. After running cdlc by hand, the new interface header also has to be explicitly included in the test (a coclass header does not include it on its behalf).
**2026-11-01 (DatagramChannel; testSocketChannel 8 → 13 tests, see §6.158)**: release full suite **244 binaries / 242 passed / 0 failed / 2 skipped / 3753 tests** (+5); aubsan testSocketChannel 13/13, zero reports. The third block of the socket family landed: Bind/Connect/IsConnected/Send/Receive/GetLocalSocketAddress/Close/IsOpen. **One implementation detail that has to be gone around**: the buffer form of Recvfrom/Sendto in the bridge accepts only a direct buffer (a heap buffer would hand the syscall a bad pointer). Send and receive were changed to go through a byte array first and then move to and from the buffer (Java copies for a heap buffer too). The first version, going through the buffer form directly, had Send return E_SOCKET_EXCEPTION. This side of IDatagramPacket has no coclass. An internal implementation that exists only for the bridge was used. 3 mutation groups red (one of them was caught in the form of a hang — that is exactly the consequence of missing the "no room, return early").
**2026-11-01 (Pipe and the two channel abstractions; B177, a segmentation fault on an empty path; the fix for CircleBuffer's occasional red; see §6.159/§6.160/§6.160b)**: release full suite **244 binaries / 242 passed / 0 failed / 2 skipped / 3758 tests** (+5: four Pipe tests, one testFile test); aubsan testSocketChannel 17/17, testFile 19/19, both zero sanitizer reports. Three things: (1) `IReadableByteChannel`/`IWritableByteChannel`/`IPipe` + coclass `CPipe` landed (send and receive changed to go through a byte array; taking over the array reference of `IOs::Pipe2` is unsafe, changed to a direct `pipe(2)`); (2) **B177**: coclass fuzz reached `CFile.Mkdirs` → `Canonicalize0` → `strlen(nullptr)`, a segmentation fault (before-change check rc=139). Fixed `Canonicalize0` and `File::Constructor(child,parent)`, and set the same-family gate at the six sites `StatMode`/`GetBooleanAttributes0`/`Access0`/`DirectoryOrFile`/`List0`/`Rename0` together (aubsan caught the first site); (3) the occasional red of `testCircleBuffer` was found to be "two reads that take the lock separately were treated as one moment". `GetState` was added so the assertion is a real invariant (strengthened, not weakened). Six runs in a row, all green. 5 mutation groups in all: 3 Pipe groups + 2 B177 groups, all red (three of them are fatal signals, which is exactly the shape they should have).
**2026-11-01 (the six Channels helper factories; new directory testChannels, 4 tests, see §6.161)**: release full suite **245 binaries / 243 passed / 0 failed / 2 skipped / 3762 tests** (+1 binary +4 tests); aubsan testChannels 4/4, zero reports. Six static factories (NewInputStream/NewOutputStream/NewChannel×2/NewReader/NewWriter) + four adapter classes; it is a view, not a copy (closing the stream closes the channel). Two places the first version stepped on: `ChannelInputStream::Read` used a relative bulk get (the channel had already pushed the position to the end) → changed to an absolute take, byte by byte; a reader test set up on a full-duplex pipe waits → changed to a byte-array stream. `minBufferCapacity` is only a hint (the reader on this side does not take a capacity). The difference is written into the cdl comment. 3 mutation groups red. **The old pitfall, the fifth time**: after CMakeLists was changed, `make` in a shell that did not have `RPC_OVER_ZeroMQ_SUPPORT_Enable` → cmake reconfigured and took ZeroMQ out, and one round of the full suite, 10 binaries, was falsely red; after reconfiguring with the environment and rebuilding comort, all green.
**2026-11-01 (half-close, ShutdownInput/ShutdownOutput; testSocketChannel 17 → 20 tests, see §6.162)**: release full suite **245 binaries / 243 passed / 0 failed / 2 skipped / 3765 tests** (+3); aubsan testSocketChannel 20/20, zero reports. After `shutdown(SHUT_WR)`, the other end reads EOF, a write is refused, and a read still goes through; after `SHUT_RD`, a read answers -1, and a write still goes through; not connected / already closed are each refused, and closing again has no side effect. 3 mutation groups: two red (not really shutting down → a hang; still allowing a write after the write side is closed → SIGPIPE rc=141), **one equivalent** (taking out the early return "after the read side is closed, answer -1" is still green — `IoBridge::Read` already translates the system's 0 into -1. That line only saves one system call).
**2026-11-01 (scatter/gather: one ask, several buffers; testSocketChannel 20 → 23 tests, see §6.163)**: release full suite **245 binaries / 243 passed / 0 failed / 2 skipped / 3768 tests** (+3); aubsan testSocketChannel 23/23, zero reports. The array parameters of `Read`/`Write` (Java's Scattering/Gathering). The next buffer's turn comes only when the previous buffer is full, and each position advances on its own. The system's `readv`/`writev` accept only a direct buffer. This version is a loop buffer by buffer (semantically equivalent, already written down). **A test-side pitfall, filed**: `Array<IByteBuffer*>` with `[]=` does not AddRef, but the destructor does Release → double free (`RefBase::DecStrong` crashes). Changed to `Set` — the comment on `IOs::Poll` had long written the same family. 3 mutation groups red.
**2026-11-01 (socket options: both sides of four settings; testSocketChannel 23 → 26 tests, see §6.164)**: release full suite **245 binaries / 243 passed / 0 failed / 2 skipped / 3771 tests** (+3); aubsan testSocketChannel 26/26, zero reports. Eight questions of `TCP_NODELAY`/`SO_KEEPALIVE`/`SO_RCVBUF`/`SO_SNDBUF`. A size <=0 answers IAE. After close, all eight questions are refused; **recorded as it is**: after setting 4096, Get often answers larger (Linux counts the bookkeeping in). What the test asserts is `>=`, not equality. 2 mutation groups red. From here the socket family has only **Selector/SelectionKey** left (the largest block).
**2026-11-02 (the first layer of the selectable face: ISelectableChannel and ConfigureBlocking of the three channels; testSocketChannel 26 → 30 tests, see §6.165)**: release full suite **245 binaries / 243 passed / 0 failed / 2 skipped / 3775 tests** (+4); aubsan testSocketChannel 30/30, zero reports. A new interface `ISelectableChannel` (ConfigureBlocking/IsBlocking/ValidOps + Java's four OP constants). The three channels each implement it (13/16/5); ConfigureBlocking really changes the descriptor (fcntl O_NONBLOCK); when not waiting, Read answers 0, Write tries once and answers 0, Accept/Receive answer empty, Send answers 0. One place recorded as it is: the bridge translates a datagram's EAGAIN into a timeout code (Java does too, for DatagramSocket). The channel layer catches it and changes it to empty. Four tests contain a **thousand-millisecond limit** assertion — the criterion that separates "answers 0 but is still waiting" from "does not wait" is here. 4 mutation groups red (the first group hung). This is the first layer of Selector. The second layer (poll + the key set) and the third layer (wakeup) follow.
**2026-11-02 (multiplexing, the second and third layers: Selector/SelectionKey and Wakeup; testSocketChannel 30 → 35 tests, see §6.166/§6.167)**: release full suite **245 binaries / 243 passed / 0 failed / 2 skipped / 3780 tests** (+5); aubsan testSocketChannel 35/35, zero reports. `ISelectionKey` (interest/ready/valid/cancel) and `ISelector` (Register/Select(poll)/take the key and the ready set by position/Close) landed. `ISelectableChannel` gained `GetFileDescriptor` (the same approach as Java's SelChImpl.getFD); `Wakeup` uses a pair of non-blocking descriptors as a gate, and drains the gate before every look. **One place corrected against ground truth**: `Cancel` only invalidates, and does not clear interest (Java does so) — the first version zeroed it, so the mutation "still watched after cancel" could not be caught; after changing it back, it went red. 5 mutation groups red (a blocking channel can be registered, cancel still watches, the ready set is not filled, wakeup does not write (a hang), the gate is not drained). **Line endings**: the files this batch touched were unified to UNIX LF (as the user required).
**2026-11-02 (line endings unified to LF: 36 files, purely mechanical)**: as required by "source lines uniformly use UNIX line endings", the 36 CRLF files written out character by character in this session were unified to LF (the project was already LF: 8251 source files vs 36). Checked file by file that "the md5 is the same after `\r` is removed". The content did not change; along the way two leftover `\r\r\n` were cleared out. After the unification the full suite was rerun: **245 binaries / 243 passed / 0 failed / 2 skipped / 3780 tests**, the same as before the unification. The agreement is written into the head of this file: files written from here on are LF throughout.

**2026-11-02 (the attachment on a key, one channel and one selector, and connecting while not waiting; testSocketChannel 35 → 40 tests, see §6.168)**: release full suite **245 binaries / 243 passed / 0 failed / 2 skipped / 3785 tests** (+5); aubsan testSocketChannel 40/40, zero reports. `ISelectionKey` gained attachment (it is still there after invalidation; Java does so); a process-level "who is watching whom" table: registering with a different selector answers ISE (Java's IllegalSelectorException), registering again with the same one gets the same key and updates interest, and after cancel/close someone else may register; `ISocketChannel` gained `Connect(addr, connected)`/`FinishConnect`/`IsConnectionPending` (starting while not waiting answers false, and `SO_ERROR` finishes it). `Select` gained the `POLLOUT` mapping of `OP_CONNECT`. **The fifth test was forced out by a mutation**: a non-blocking connect on loopback is always EINPROGRESS. The branch "already connected, answer true" had never been walked — it was pinned only after a boolean-form connect test of a blocking channel was added. 3 mutation groups red (the third group was green in the first round, for exactly this reason).
**2026-11-02 (the Set view of Selector; testSocketChannel 40 → 41 tests, see §6.169)**: release full suite **245 binaries / 243 passed / 0 failed / 2 skipped / 3786 tests** (+1); aubsan testSocketChannel 41/41, zero reports. `GetKeys`/`GetSelectedKeys` are held in this side's own `CHashSet`. **One difference is written in the contract**: Java is a live view; this side is a copy of that moment (after cancel the old copy is still there, and the test pins it). 2 mutation groups red. From here the four shape differences recorded in §6.166 (the Set view, attachment, non-blocking connect, IllegalSelectorException) **have all landed**; the part of the socket/selector family that can land on the face already implemented has been cleared. Further out is the remaining face of `java/util` and `java/lang/String`.
**2026-11-02 (the other half of Arrays: Sort and CopyOfRange; testArrays 45 → 51 tests, see §6.170)**: release full suite **245 binaries / 243 passed / 0 failed / 2 skipped / 3792 tests** (+6); aubsan testArrays 51/51, zero reports. `Arrays` had long had only `BinarySearch` and no `Sort` (the tool was missing one leg). `CopyOfRange` was missing too — this batch fills them in: whole-array / range sort of seven primitive types, four object forms (natural order / comparator, **a stable sort**, Java's promise about equal elements); `CopyOfRange` of eight types (the part out of range is filled with 0/null, a start out of range answers AIOOBE, a start greater than the end answers IAE). Two places recorded as they are: there is no `ClassCastException` code, so IAE is answered; when a comparison fails, sorting stops halfway and the failure is handed back as it is. 3 mutation groups red. **One process lesson**: the script that inserted the test this time missed the assertion. The anchor was written `char** argv` while the file is `char **argv`, so "it silently did not get inserted" and still printed success — after this, every insertion has to read the file back and check the TEST count.
**2026-11-02 (the text / deep hash of Arrays, and the boundaries of StringBuilder; testArrays 51 → 55, testStringBuilder 29 → 31, see §6.171/§6.172)**: release full suite **245 binaries / 243 passed / 0 failed / 2 skipped / 3798 tests** (+6); aubsan testArrays 55/55, testStringBuilder 31/31, zero reports. `Arrays::ToString` (nine element types; `null` and "empty but not null" pinned separately), `DeepToString`/`DeepHashCode` (the same shape as the existing `DeepEquals`, using `Array<Array<T>>`); StringBuilder gained one "every place that is not a place, the same code" and one "empty text accepts a question that changes nothing". **One place corrected against ground truth**: `Delete(0,9)`/`Replace(0,9,"x")` I thought should be refused. A JVM probe proved Java **truncates** — the implementation is right, and my memory was wrong. **One model difference, filed**: `Char` is `char32_t` (a whole code point). The code-point family here is the character family. Building another set under the Java names would be a duplicate, so it is not done. 5 mutation groups red (3 Arrays groups + 2 StringBuilder groups).
**2026-11-02 (the wrapper family of Collections: SynchronizedMap added; testCollections 35 → 38 tests, see §6.173)**: release full suite **245 binaries / 243 passed / 0 failed / 2 skipped / 3801 tests** (+3); aubsan testCollections 38/38, zero reports. Of the 53 methods of `CollectionsTest`, this side had long been missing a whole block of wrappers: `UnmodifiableList/Set/SortedMap` and `SynchronizedCollection/List/Set` already existed, and **there was no `SynchronizedMap`**; this batch adds it (the class + two factories. All 16 questions `AutoLock` and then hand the question on, as it is, to the map that is wrapped). Two places recorded as they are: `IMap` on this side has no `ToString` question (follow what the interface actually has; do not add one out of nothing); when `Equals` asks "are you me" it answers true directly — handing it to the wrapped map would lock again on the same mutex. 2 mutation groups red. Still missing: `SynchronizedSortedMap`/`SortedSet`, `UnmodifiableSortedSet`, `CheckedXxx`, `NewSetFromMap`/`AsLifoQueue` (the last two have no corresponding API).
**2026-11-02 (the other half of the wrapper family: SynchronizedSortedMap/SortedSet and UnmodifiableSortedSet; testCollections 38 → 42 tests, see §6.174)**: release full suite **245 binaries / 243 passed / 0 failed / 2 skipped / 3805 tests** (+4); aubsan testCollections 42/42, zero reports. All three sorted wrappers are implemented: the reading half `AutoLock`s and then forwards to the wrapped container, and **every stretch handed out carries the same lock** (Java does so); `Add` of an unmodifiable sorted set refuses, and **the stretch handed out is unmodifiable too** (the classic hole "an unmodifiable collection hands out a modifiable stretch"). Three compile-time lessons, filed: `SynchronizedSortedMap` must be written after `SynchronizedMap`, `ISortedSet` has to be included explicitly, and `ISortedSet` brings its own `Add`/`GetIterator` slots (it does not inherit `ISet`), so all three new classes have to implement them. One expected value was computed wrong and corrected (`TailSet("b")` is 2, not 3, after `"aa"` was added). 3 mutation groups red.
**2026-11-02 (Selector's Set changed from a copy to a live view; testSocketChannel 41 → 42 tests, see §6.175)**: release full suite **245 binaries / 243 passed / 0 failed / 2 skipped / 3806 tests** (+1); aubsan testSocketChannel 42/42, zero reports. `GetKeys`/`GetSelectedKeys` now answer a **live view** that changes with the selector (`GetSize`/`IsEmpty`/`Contains` ask afresh each time, add and delete are uniformly UOE, and a walk takes the moment the walk starts), aligned with Java; **the ready set can be removed from, and removing means cancelling ready** (Java's dereference semantics). The key itself still stands. The "copy" stretch in §6.169 was changed accordingly. 3 mutation groups red. **With this one done, the four items on the user's list have all landed**; the remaining classes of `java/util` and `java/lang` are **not implemented** on this side (Enum*/Identity*/Weak*/Scanner/Timer/ResourceBundle/18 exception classes). That is a missing feature face, not a test gap.
**2026-11-02 (Collections.NewSetFromMap: a set played by the keys of a map; testCollections 42 → 45 tests, see §6.176)**: release full suite **245 binaries / 243 passed / 0 failed / 2 skipped / 3809 tests** (+3); aubsan testCollections 45/45, zero reports. `CreateSetFromMap(IMap*)` landed: Add is `Put(key, TRUE)` and answers "it was empty", Remove answers "it was there", Contains asks `ContainsKey`, and one walk and `ToArray` walk the map's key set — "what is in the set" and "what the map's keys are" are the same thing. The value put in is **that one** boxed true in the process (what Java puts in is also that one `Boolean.TRUE`). One place recorded as it is: its iterator **can remove** (it walks the iterator of the map's key set; Java does too), which differs from the key set of `Selector` in §6.175. 2 mutation groups red. Of the names "this side has no corresponding API" on the list, only `AsLifoQueue` remains.
**2026-11-02 (Collections.AsLifoQueue: a double-ended queue used as a last-in-first-out queue; testCollections 45 → 48 tests, see §6.177)**: release full suite **245 binaries / 243 passed / 0 failed / 2 skipped / 3812 tests** (+3); aubsan testCollections 48/48, zero reports. `CreateAsLifoQueue(IDeque*)` hands back an `IQueue`: `Offer`→`OfferFirst`, `Poll`→`PollFirst`, `Peek`→`PeekFirst`. `Add`/`Remove`/`Element` are forwarded by `AbstractQueue` (Java does so too, and implements only five questions); it is a view, not a copy. One calling face, filed: `GetSize`/`Contains`/`GetIterator`/`Clear` are on the `ICollection` slot. The test has to ask with `ICollection::Probe(queue)`. 3 mutation groups red. **"No corresponding API" on the list is cleared to zero from here**; what remains, `CheckedXxx` and the whole missing classes (Identity/Weak/Enum/Scanner/Timer/ResourceBundle/18 exception classes), belongs to the feature face.
**2026-11-02 (CheckedCollection: the type is checked at the moment it is put in; testCollections 48 → 51 tests, see §6.178)**: release full suite **245 binaries / 243 passed / 0 failed / 2 skipped / 3815 tests** (+3); aubsan testCollections 51/51, zero reports. `CreateCheckedCollection(ICollection*, const InterfaceID&)`: the type check uses `obj->Probe(iid) != nullptr` (the counterpart of `Class.isInstance`). A wrong one answers `E_CLASS_CAST_EXCEPTION` (that code already exists in `como::core`); **`AddAll` checks all of them first and then adds** (consistent with Java's `checkedCopyOf`. If one of a batch is wrong, not one goes in); `Remove`/`Contains` do not check. 3 mutation groups red. Still missing: `CheckedList`/`CheckedSet`/`CheckedMap`, and so on.
**2026-11-02 (CheckedList: the two entries that are the list's own also have to check; testCollections 51 → 54 tests, see §6.179)**: release full suite **245 binaries / 243 passed / 0 failed / 2 skipped / 3818 tests** (+3); aubsan testCollections 54/54, zero reports. `CreateCheckedList(IList*, const InterfaceID&)` inherits `CheckedCollection` and then implements `IList`: `Set(index)`/`Add(index)` each check on their own. `SubList` **wraps one more layer** (a collection that has been checked does not hand out a stretch that cannot be checked, the same family as "an unmodifiable collection must not hand out a modifiable stretch"). `AddAll(index, c)` checks all of them first and then adds. 3 mutation groups red. Still missing: `CheckedSet`/`CheckedSortedSet`/`CheckedMap`/`CheckedSortedMap`, and the whole missing classes (Identity/Weak/Enum/Scanner/Timer/ResourceBundle/18 exception classes).
**2026-11-02 (the checked family filled out: Set/SortedSet/Map/SortedMap; testCollections 54 → 58 tests, see §6.180)**: release full suite **245 binaries / 243 passed / 0 failed / 2 skipped / 3822 tests** (+4); aubsan testCollections 58/58, zero reports. `CreateCheckedSet`/`CreateCheckedSortedSet`/`CreateCheckedMap` (one type each for the key and the value)/`CreateCheckedSortedMap`: each half checks its own, `PutAll` checks all of them first and then adds, and the views handed out (keySet/values/each stretch) **are each wrapped one more layer**. **One C++ note, filed**: the methods of `ISet` have the same names and the same signatures as `ICollection` but are **two pure-virtual slots**. Inheritance cannot satisfy them. `CheckedSet` must declare the whole `ISet` slot explicitly (a compile report of abstract comes from exactly this). **One thing known to be undone, and written down**: `GetEntrySet` is not wrapped, so `SetValue` through the entry set is not checked (Java uses a checked entry). 3 mutation groups red. The checked family is complete from here; what remains is the whole missing classes (Identity/Weak/Enum/Scanner/Timer/ResourceBundle/exception classes).
**2026-11-02 (IdentityHashMap: a map that matches by identity; testCollections 58 → 61 tests, see §6.181)**: release full suite **245 binaries / 243 passed / 0 failed / 2 skipped / 3825 tests** (+3); aubsan testCollections 61/61, zero reports. A flat open-addressing table written on top of `AbstractMap` (keys on even slots, values on odd slots, the probe chain gathered in after a delete, growth at 2/3, a null key allowed). The entry set and the iterator come with it (`keySet`/`values` are derived by `AbstractMap`). Semantics: keys that are equal but are different objects are two pairs, values are also compared by identity, and `Equals` judges by the same batch of objects. **Three real bugs, filed**: (1) `mTable = bigger` is a double free (`Array` copy-assignment shares the payload) → changed to `std::move`; (2) an `IInterface**` out-parameter must `REFCOUNT_ADD` (`HashMap::Remove` has this line. I missed it, and aubsan reported heap-use-after-free); (3) `KeyAt(0)` was written by mistake inside `AnEntry` (caught at compile time). 3 mutation groups red. **The old pitfall, the sixth time**: one batch of release `make` did not have `RPC_OVER_ZeroMQ_SUPPORT_Enable`/`COMO_WITH_STRESS_TEST`. cmake reconfigured and took ZeroMQ out, and 10 binaries were falsely red; after rebuilding comort with the environment, all green. Whole classes still missing: WeakHashMap/EnumMap/EnumSet/Scanner/Timer/ResourceBundle/exception classes.
**2026-11-02 (the missing unmodifiableCollection factory added; §7.19 arranges the dependency list of the missing classes; testCollections 61 → 62 tests)**: release full suite **245 binaries / 243 passed / 0 failed / 2 skipped / 3826 tests** (+1); aubsan testCollections 62/62, zero reports. `UnmodifiableCollection` had long been a **private base class, with no factory** — Java's `Collections.unmodifiableCollection` was indeed missing. This batch adds it (the reading questions are forwarded to the wrapped collection, the changing ones are uniformly UOE, and the wrapped collection is not changed). 1 mutation group red. **§7.19**: the remaining "whole classes missing" were arranged into a list by dependency and by what blocks them — `Timer`'s foundation is complete (`Thread`+`CPriorityQueue`), suggested for the next batch; `Scanner`/`ResourceBundle` each need a round; `WeakHashMap` is blocked by "there is no java.lang.ref", and `EnumMap`/`EnumSet` are blocked by "there is no java.lang.Enum"; the 18 exception classes are recorded as a **model difference** (this side uses `ECode`), and are not done.
**2026-11-02 (Timer/TimerTask: it runs when the time comes, and runs again by rate or by delay; testCollections 62 → 66 tests, see §6.182)**: release full suite **245 binaries / 243 passed / 0 failed / 2 skipped / 3830 tests** (+4); aubsan testCollections 66/66, zero reports. An ordinary C++ class (not through CDL, the same approach as `Collections`): a `std::thread` worker plus `mutex`/`condition_variable`. Pick the task whose time comes first, and release the lock to run it; by rate, add the period from **the moment it was supposed to run** (being late does not push it back); by delay, add the period from **the moment it finished running**. Cancel at two layers (task level / timer level) + `Purge` removes and counts; five groups of refusal (NPE/IAE×3/ISE). 3 mutation groups red — the third group was **equivalent** in the first round (the loop exits with `mCancelled`, and marking task by task affects only `Purge`/`IsCancelled`). It turned red only after an assertion was added. **Timer on the §7.19 list is cleared**; what remains, Scanner/ResourceBundle, each needs a round. WeakHashMap/EnumMap are blocked by the reference stack and by enums.
**2026-11-02 (Scanner: split tokens on whitespace, and take a number on demand; testCollections 66 → 69 tests, see §6.183)**: release full suite **245 binaries / 243 passed / 0 failed / 2 skipped / 3833 tests** (+3); aubsan testCollections 69/69, zero reports. An ordinary C++ class (the same approach as Timer; the source is `IReader`): a token is cut on whitespace, `HasNext` only looks and does not take (a slot waiting to be taken), and `NextLine` counts a token waiting to be taken into the current line; the three kinds of number go through `StringUtils::Parse*`. **Not a number answers `E_NUMBER_FORMAT_EXCEPTION`, and the token is not consumed** (Java answers InputMismatch and does not consume). **Two differences written down**: Java is driven by a regular expression (`useDelimiter`/`hasNext(Pattern)`); this side splits tokens only on whitespace; it accepts only `IReader`, and does not wrap an encoding around a stream itself (that is `Channels`' work). An implementation detail: `Char` is `char32_t` and `String` has no `+= Char`. The text is accumulated character by character as UTF-8 in a `std::string` and then turned into a `String`. 3 mutation groups red. **Scanner on §7.19 is cleared**;
what remains is the ResourceBundle family (loading and the locale fallback chain have to be settled first) and the two blocked items.
**2026-11-02 (the ResourceBundle family: the search directory is given by the caller; testCollections 69 → 71 tests, see §6.184)**: release full suite **245 binaries / 243 passed / 0 failed / 2 skipped / 3835 tests** (+2); aubsan testCollections 71/71, zero reports. The "loading strategy has to be settled first" of §7.19 was **settled in this batch and written as code**: `GetBundle` takes a **directory** (Java walks the class path; this side has no class loader). It looks for `.properties` in the order `name_lang_COUNTRY`→`name_lang`→`name`, and `.` is a path separator; the one that hits is the **parent** of the ones after it (a wider locale). `GetString` falls back level by level. If none of them has it, the answer is `E_MISSING_RESOURCE_EXCEPTION` (a newly added code). **Toolchain, filed**: the code was added in `Exceptions.cdl`. I wrote `0x8001010c` by hand. The generator gave `0x8001090e`, and it landed in **`como::util`** — **the code value follows what is generated**. 3 mutation groups red. **On §7.19 only the two blocked items remain** (WeakHashMap's reference stack, EnumMap/EnumSet's enums) and the exception classes recorded as a model difference.
**2026-11-02 (a criterion added for the two readers that "have every character in hand"; new directory inhandreaders, 8 tests; leak detection turned on along the way, see §6.185)**: release full suite **246 binaries (+1) / 244 passed / 0 failed / 2 skipped / 3843 tests (+8)**; aubsan testInHandReaders 8/8, zero reports. `StringReader`/`CharArrayReader` had long **had an implementation and zero tests**. This batch adds them (five groups of criteria: read / buffered read / skip / mark / close, including `Mark(a negative)` and "after close, every question is uniformly E_IO_EXCEPTION, and closing again reports no error"); "a length past the end of the array is not refused, and it only reads to the end" of `CharArrayReader` is pinned as its constructor's comment says. 3 mutation groups red. **One thing that had never been done, done along the way**: `detect_leaks=1` was turned on and testCollections was run (71 tests) — **not one leak comes from code newly written in this session** (IdentityHashMap/Timer/Scanner/ResourceBundle/each wrapper class). All 6 are pre-existing items (the ZMQ thread pool, 5 static Strings in generated code). What would have to be touched is the runtime and code generation, which does not belong to this batch. **Conclusion: the new code is right on the reference count**.
**2026-11-02 (SequenceInputStream: two streams read as one; new directory, 5 tests, see §6.186)**: release full suite **247 binaries (+1) / 245 passed / 0 failed / 2 skipped / 3848 tests (+5)**; aubsan testSequenceInputStream 5/5, zero reports. **A new implementation** (base class + coclass + cpp + cdl + three registrations): read until the first one answers -1 (and close the first one so it is dropped), then read the second; `Available` answers **the one being read**; `Read(buf,off,len)` **can cross the boundary** (when the first one is used up, that same call turns to the next one and keeps filling); after the whole thing is closed, each of its own questions is `E_IO_EXCEPTION`. The two that were joined **are only required to be closed** (`Close` of `ByteArrayInputStream` is a no-op in Java — my first version of the assertion was wrong, the test went red on the spot, it was corrected, and the reason was written into a comment). Only two are accepted (Java's Enumeration form does not exist on this side. Several are joined two by two). **Four registration footholds, filed**: a coclass wants `COMO_OBJECT_IMPL` into `io.cpp`; the `_como_io_CXxx.cpp` generated by cdlc has to be registered **by hand** into `libcore/src/CMakeLists.txt` (a list, not a glob); the class declaration **must not** write `, public IInputStream` again (the base class already implements it; ambiguous base); the source file has to be registered into `como/io/CMakeLists.txt`. 3 mutation groups red.
**2026-11-03 (the other half of the contract of LineNumberInputStream: the bytes that are read have to be translated; testLineNumberInputStream 6 → 12 tests, B188, see §6.195)**: release full suite **243 binaries / 242 passed / 0 failed / 8 skipped / 3851 tests (+6)**; aubsan testLineNumberInputStream 12/12, zero reports.
**2026-11-03 (a whole-library audit of "a pointer parameter and a pointer return value are not checked for null"; testBugHuntNullProbe 89 → 99 tests, B189)**: release full suite **243 binaries / 242 passed / 0 failed / 8 skipped / 3861 tests (+11)**; aubsan testBugHuntNullProbe 98/98, zero reports (before the ChoiceFormat test was added). The scanner (`/home/xilong/hd8t/tmp/nullcheck/scan_nullparam.py`: a function definition → `[in] X* p` → whether there is a null check before the first `p->`, whitelist `VALIDATE_NOT_NULL`/`this==p`/a static `Probe`) scanned out 310; `BigDecimal::From`/`BigInteger::From` are raw casts, and null goes straight through. That is the second kind of pattern (a getter/cast result used as an object without a null check). Java semantics compared one by one against the JVM: `add(null)`, `add(null,mc)`, `add(x,null mc)`, `new File((URI)null)`, `new TreeSet((SortedSet)null)`, `new String(b,(Charset)null)`, `inDaylightTime(null)`, `parse(text,null)` are uniformly NPE, and `equals(null)` is uniformly false. 13 sites fixed (both forms of `Add` of BigDecimal + `AddAndMult10`, including the return value of `GetUnscaledValue()`, File, TreeSet, StringFactory, ZoneInfo, ChoiceFormat, and six `Equals`); **before the change, all 8 public entries segfaulted**. The criterion went into `test/bug_hunting/nullprobe` (ten `PublicEntryNullArgument*` tests, including the reverse check "the true sum is still 4.0"). 186 internal helpers (straight translations of harmony) were not each given a guard: Java already checks for null one by one at the public entry, the internal agreement is non-null, and the scanner is kept on file as a tool. §6.195 pinned only **the count**. This batch used a JVM probe (`test/libcore/probes/io/linenumberinputstream/LNB.java`) to match the other half: Java's `LineNumberInputStream` **hands both `\r` and `\r\n` out as one `\n`** (`a\rb` reads out `97 10 98`, not `97 13 98`), `available()` answers **half of what is underneath** (4 raw bytes answer 2), and what `mark` brings back also includes the byte that was peeked at by `\r` (the `pushBack` register in the Android source). The implementation was rewritten character by character from Android: the state changed from "was the previous one `\r`" to a single-byte `mPushBack` register. A single read is translated by Android's switch. A bulk read **is calling the single read one by one** (the Android original is so, and along the way it roots out an out-of-range write of a cross-boundary peek). A new `Available` override was added; `mark`/`reset` bring the register back. **8 mutation groups, 7 red + 1 truly equivalent** (`reset` does not bring `mPushBack` back: the byte in the register has already been consumed out of the layer underneath, and the mark position is just after it, so what the two paths take back is the same byte — Java's `markPushBack` is redundant with the mark position of the layer underneath, and it is kept following Android).

**2026-11-02 (CharArrayWriter: characters accumulate in an array that grows; new directory, 5 tests, see §6.187)**: release full suite **248 binaries (+1) / 246 passed / 0 failed / 2 skipped / 3853 tests (+5)**; aubsan testCharArrayWriter 5/5, zero reports. **Added the `ICharArrayWriter` interface + `CharArrayWriter` + a coclass**: what is written accumulates in an array that grows (initial 32, or given by the constructor, doubled as needed). `ToCharArray`/`ToString` **do not consume**. `ToCharArray` is a **copy**. `Reset` clears but keeps the room. `Flush`/`Close` are no-ops, and **it can still be written after close**. 3 mutation groups red. **Four footholds, filed**: (1) when inserting a block into cdl, the anchor has to be "the end of the whole block". I inserted between the `[version]` of `CStringWriter` and `coclass`, and the parser reported `[ is not expected`; (2) `COMO_INTERFACE_IMPL_2(..., IWriter, ICharArrayWriter)` is a **duplicate slot** (the base class already implements `IWriter`). Changed to `IMPL_1`; (3) **the real segmentation fault was not calling the base-class constructor** — `Writer::Constructor()` is what sets `mLock` to `this`. Missing it, `AutoLock` dereferences a null pointer. **aubsan gave the exact stack once** (under release, only a non-virtual thunk crash was seen); (4) the out-parameter of `ToCharArray` is `Array<Char>**`. **Lesson: for a subclass of `Writer`/`Reader`, the first thing the constructor does is call the base-class constructor.**
**2026-11-02 (LineNumberReader: count lines; new directory, 6 tests; and the fragile sampling of testLlmDevice was fixed, see §6.188)**: release full suite **249 binaries (+1) / 247 passed / 0 failed / 2 skipped / 3859 tests (+6)**; aubsan testLineNumberReader 6/6, zero reports. **The criterion comes from a JVM probe** (dotted character by character): `a\nb\nc` reads to the end and answers **3** (a last line with no line ending has to be counted at EOF too), `a\r\nb` answers 2, and a lone `\r` Java counts once while this side **does not** (the difference is written down); after `SetLineNumber`, counting continues, and `Mark`/`Reset` bring the count back. 3 mutation groups red. **A cdl pitfall**: a coclass constructor parameter cannot be named `in` (a keyword). **Another matter**: after one coclass was added, testLlmDevice's "build at least 30" failed — it was found that it **samples repeatedly by a random index**. Once `ofReal.size()` changes, the sampling as a whole shifts (retested with the previous commit, 16/16 green, confirming it is unrelated to the implementation). Fixed by **strengthening**: sampling was changed to **without repetition** (a partial Fisher–Yates), and the lower bound was changed to **"three quarters of what was sampled"** rather than a hardcoded 30. After the fix, three runs in a row, 16/16 green.
**2026-11-02 (PushbackReader: a reader that can spit back; new directory, 5 tests; the conclusion that Filter* has no coclass, see §6.189)**: release full suite **250 binaries (+1) / 248 passed / 0 failed / 2 skipped / 3864 tests (+5)**; aubsan testPushbackReader 5/5, zero reports. **One thing that was looked up and then not done**: `FilterInputStream`/`FilterOutputStream` **have no coclass** (abstract base classes; harmony also instantiates them through subclasses), while the corresponding subclasses `BufferedInputStream`/`DataInputStream`/`BufferedOutputStream` **already each have a test directory**. Building another directory on its own would have had no way to instantiate and would also have been a duplicate — the temporary directory was deleted, filed as it is. **What was done is `PushbackReader`**: `IPushbackReader` + a base class + a coclass + five registrations; what was spit back comes out first, **the last spit is read first**, a stretch keeps its original order, the room is limited (full is UOE, 0 is IAE), both read and skip go through the room first, **mark is not supported**, and after close every question is refused. 3 mutation groups red. **Generated signatures, filed**: cdl's `[in] Array<Char>` is generated into C++ as `const Array<Char>&`.
**2026-11-02 (RandomAccessFile: read and write a file by position; new directory, 6 tests, see §6.190)**: release full suite **251 binaries (+1) / 249 passed / 0 failed / 2 skipped / 3870 tests (+6)**; aubsan testRandomAccessFile 6/6, zero reports. **This batch does the 13 questions of the byte layer** (Read×2/ReadFully/Write×3/GetFilePointer/Seek/Length/SetLength/SkipBytes/Close + the modes "r"/"rw"). The 18 questions of the primitive types are the IDataInput/IDataOutput face, left for the next batch (written down). **pread/pwrite** are used, and the process-shared cursor is not moved; the position may go past the end (a read gets -1, and a write grows it only when it writes there); `ReadFully` answers the whole stretch or not at all, and **what was already read when it fails still counts, and the position stops at the end**; `SetLength` truncates / zero-fills; all three ways of changing it are refused in read-only mode. 3 mutation groups red. **Three real lessons**: (1) **`==` of `String` is not a content comparison** — `mode == String("r")` never holds. `New` answers `0x80000002` (IAE) directly. It took a long time to find; comparing strings on this side is `Equals` throughout. (2) **`std::mutex` + nested locking = deadlock** (`ReadFully`→`Read`, `SkipBytes`→`Length`). The test hung. Changed to `recursive_mutex`, and the reason is noted. (3) `[in] Array<Byte>` is generated into C++ as `const Array<Byte>&`.
**2026-11-02 (the primitive-type family of RandomAccessFile: 22 questions filled in; testRandomAccessFile 6 → 10 tests, see §6.191)**: release full suite **251 binaries / 249 passed / 0 failed / 2 skipped / 3874 tests (+4)**; aubsan testRandomAccessFile 10/10, zero reports. Big-endian read and write; `Float`/`Double` are played back **by bytes** (NaN/-0.0 as they are too); `WriteChar` writes only two bytes (the same as Java's char, written down); **`WriteUTF` was handwritten** (the `IDataOutputStream` on this side has no `WriteUTF`. It exists only on the `DataOutputStream` class). **`ReadUTF` reuses** the existing `IDataInputStream` (the length + the bytes are reassembled into a memory stream and handed over); a whole-value read that does not come out even answers `E_EOF_EXCEPTION`, and what was already read still counts. 3 mutation groups red. **Toolchain, filed**: after a method is added to an interface, **the generated stubs of a test directory are not regenerated automatically** — first it reported "there is no WriteInt", and an old binary paired with the new library then reported a `Close` failure that could not be made sense of; delete the generated files of the test directory and make again.
**2026-11-02 (FileWriter/FileReader; and, at one real problem that was pointed out, every array allocation in libcore was checked; the whole set, 252 binaries / 3880 tests)**: release full suite **252 binaries (+1) / 250 passed / 0 failed / 2 skipped / 3880 tests (+6)**; on the aubsan tree the seven affected binaries, **111 tests, all green** (randomaccessfile 10, collections 71, filetextstreams 6, inhandreaders 8, pushbackreader 5, linenumberreader 6, chararraywriter 5). **Added `FileWriter`/`FileReader`** (§6.192): composed the Java way — a file stream + a transcoder of the default charset, **not one line of read/write logic of its own**; four / two constructors. A bare `FileDescriptor` is not accepted (written down). **After the fatal point of `Array<T>(n)` was pointed out, the whole library was swept** (§6.193/§6.194): **330 array constructions in the whole library, of which 124 "write into it after building it, but never asked whether the build succeeded"** (41 files; `math/Logical.cpp` 19 and `util/Formatter.cpp` 10 are the densest). This batch fixed **nine sites in `como/util`** (ToArray of ArrayList/LinkedList, Collections::Sort, two sites of BitSet, Properties, two sites of Objects, `ACharAsText` of Arrays) + **five sites of `RandomAccessFile`** (`ReadWhole` was changed along the way to "allocate once, fill stretch by stretch", and no longer asks the allocator for a stretch every round) + the allocation sites of `IdentityHashMap`/`CharArrayWriter`/`PushbackReader`/`LineNumberReader` each; when growth fails, **the container stays as it was**. **Recorded as it is**: this path **has no mutation that can be done** (it needs the allocator to really fail). It is guaranteed by reading the code; **115 sites remain** (core 14, io 13, math 26, text 13, util 21, other 8), left for the next batch. Among them `math/Logical.cpp` and `util/Formatter.cpp` have to be looked at in context, one by one.
**2026-11-02 (LineNumberInputStream: a line count on a byte stream; new directory, 6 tests, see §6.195)**: release full suite **253 binaries (+1) / 251 passed / 0 failed / 2 skipped / 3886 tests (+6)**; aubsan testLineNumberInputStream 6/6, zero reports. **The criterion likewise comes from a JVM probe, and it differs from `LineNumberReader`**: `a\nb\nc` answers **2** on this side (the end is not padded), `\r` counts once, and the two halves of `\r\n` count only once; while the reader of §6.188 answers **3** for the same text (the end pads the last line), and a lone `\r` does not count. **The same name, a different thing. The two contracts are each pinned, and each written down**. `setLineNumber` replaces. `mark`/`reset` bring back two pieces of state, "the count + whether the previous byte was `\r`" (otherwise, reset after `\r` and then reading `\n` would count twice). **Implementation, filed**: the construction of `FilterInputStream` is a C++ constructor, and the `Constructor` called afterwards is a method, so a parameterless C++ constructor was given (`FilterInputStream(nullptr)`) + `mIn` is assigned inside `Constructor`; it has no `mLock`. It uses its own `recursive_mutex` (`Skip` calls `Read`). `Constructor(nullptr)` answers NPE. 3 mutation groups red.
### 6.207 The ground-truth probes have been taken into test/libcore/probes (2026-11-03)

The source probes of the ground-truth tables of the successive batches have been taken into the repository by the convention `probes/<area>/<test subject>/Probe.java` (commit 5801c995). The README's register lists, one by one, "the probe / what it asks / which test it feeds / the line count / which section it is written in". From here on, when a new oracle is written, put it straight into that directory and register it. Do not leave it in a temporary directory again; the `/home/xilong/hd8t/tmp/jprobe/` paths written in the earlier sections of this file are superseded by the file of the same name under `test/libcore/probes/`.
