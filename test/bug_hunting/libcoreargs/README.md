# test/bug_hunting/libcoreargs —— 元数据允许的每个实参，都试一遍

一句话：**libcore 每个公开方法的每个入参，都按元数据允许的最坏的那样给一次，看被调用方是不是在用它之前看过它。**

这里问的不是「能不能通过反射调到」（那是 `test/bug_hunting/reflect` 的事），而是
「元数据没拦住的东西，实现有没有拦住」：对象参数可以是「根本没有对象」，下标可以是负数或
比任何东西都大，枚举可以是没人起过的数字，数组可以说自己装着远多于它真有房间装的元素，
字符串可以是空串、一个从没被赋过值的 `String`、或者七十二万个字符。

---

## 1. 被测的是谁，问的是哪一个问题

```
libcore.so 的全部 coclass → 每个接口 → 每个方法 → 每个「进去的」参数
                                                → 每个候选值 → 一次调用
```

遍历只用元数据（`CoGetComponentMetadataWithPath` + `IMetaCoclass::CreateObject(iid)`），
这个测试里没有引用任何一个 libcore 头文件，也没有写死任何一个方法名 ——
所以给 coclass 新加一个方法时，这里不必改一行也会跟到它。

**失败在这里不算缺陷**：这些调用绝大多数本来就应当失败（对象造出来没人给过状态、
参数荒唐），所以 `Invoke` 的 ECode 从头到尾没有被看过一眼。
唯一被看的是：**调用者有没有活着出来**。

---

## 2. 为什么每次调用都在一个自己的子进程里

`InChildOfItsOwn()`：`fork()` → 子进程 `alarm(2)` → 组装参数清单 → `Invoke` → `_exit(0)`。
三件事因此成立：

| 事实 | 为什么重要 |
|---|---|
| 一个杀死调用者的方法不会带走它后面的遍历 | 那只是一个死掉的子进程；父进程用 `WIFSIGNALED` 认出它，继续走 |
| 「从不回答」与「回答得难看」能分开 | 前者是 2 秒到后的 `SIGALRM`，后者是 `SIGSEGV` / `SIGABRT` —— 两种缺陷，分开记名 |
| 被调方对这个进程做的一切是对副本做的 | 写坏的内存、打开的 fd、改过的全局量，都随子进程一起消失 |

父进程只看 `Outcome`：`Answered`（回来了，不管 ECode 是什么）、`Died`（信号死的，
记 `strsignal()`）、`GaveUp`（2 秒没回）、`Left`（非零退出）。后三者都算 fault，
并且**每一条都当场打到 stderr，并列出是谁**：

```
FAULT CThread IThread::ParkFor argument 0 (Long) given 0: did not answer at all
FAULT CStringWriter IWriter::Append argument 1 (Integer) given 0: Segmentation fault
```

格式是 `coclass interface::方法 参数序号 (kind) 给了什么: 结果` ——
一行就是一个可以直接拿去建最小复现的东西。

---

## 3. 给了什么

按 kind 一张候选表（`Candidates()`），挑的都是「元数据允许、实现多半没想到」的那几个：

- 数值：`0`、`-1`、`INT_MIN` / `INT_MAX`（`Long` 用 `LLONG_*`，`Short` 用 `SHRT_*`）；
- 浮点：`0`、`-1`、`NAN`、`INFINITY`、`FLT_MAX` / `DBL_MAX`；
- `String`：空串、一个从没被赋值的 `String`（连空串都不是）、720000 个字符；
- `Enum`：`0`、`-1`、`INT_MIN`、`INT_MAX`（元数据里没人叫过这些名字）；
- `HANDLE`：`0`、`(HANDLE)-1`；`ECode`：`0`、`-1`；
- `Interface`：`nullptr`（不给对象）；
- 三种 id（`CoclassID` / `ComponentID` / `InterfaceID`）：全零；
- `Array`：一个元素、**一个空数组**，以及「没有字节却说自己有 4096 个」的那种
  （`Triple{mData = nullptr, mSize = 4096}` —— 元数据允许它，实现多半是照着信的）。

**一次只考一个参数**：其余参数给各自的平常值（`DefaultOf()`，一个对象、空串、一个元素的数组）。
这样一次出错能被算在那个拿了荒唐东西的位数头上，而不是「十一个里面不知道是哪个」。

**出参先垫地方**：三个出方向（`OUT` / `IN_OUT` / `OUT_CALLEE`，同
`CArgumentList::ArgumentComesOut`）在调用前都先给一块地方（`LayOut()`，每种 kind 一个槽）。
理由写在 `OutSlot` 的注释上：什么都不给的话，答案没有地方可写，而被调方既不能拒绝它
也不能报错，只能让进程当场倒下 —— 那是这份测试自己的毛病，不能算到被测代码头上。

**刻意不问的两类**（`kLeftAlone`）：

1. 会改动这台机器的：`Delete` / `Remove` / `Write` / `Copy` / `Kill` / `Execute` / `Reboot` /
   `Shutdown` … —— 该不该检查自己拿到的是什么，值得问；拿着一份随机的参数清单真去跑，不必。
2. `AddRef` / `Release` —— 同一个 coclass 的用例共用一个对象，谁放手都会让其余用例对着一个
   已经不存在的对象提问。

只出不进的参数也不作替换对象：`TakeInPart()` 为真的那些才会被换成候选值。

---

## 4. 怎么跑

```bash
source build/envsetup.sh            # 注意：它会改当前目录
como_linux_x64                      # 必须调一次目标函数，OUT_PATH 才有值
export RPC_OVER_ZeroMQ_SUPPORT_Enable=enable
cd "$OUT_PATH" && make -j16 testBugHuntLibcoreArgs

cd "$OUT_PATH/test/bug_hunting/libcoreargs"
export LD_LIBRARY_PATH=$OUT_PATH:$OUT_PATH/system:$BIN_PATH
./testBugHuntLibcoreArgs
```

已经登记在 `test/bug_hunting/CMakeLists.txt`（第 60 行 `add_subdirectory(libcoreargs)`），
所以 `runAllTests.sh` 会当它是一个普通测试二进制来跑 —— 而正因为它有调查结果（§6），
**它会红**。这件事的处理办法写在 §6。

三个环境变量：

| 环境变量 | 默认 | 作用 |
|---|---|---|
| `LIBCOREARGS_LIMIT` | 0（走完） | 总共做多少次调用就停。每次调用一次 fork，约 10 ms；用这个把一次普查切成任意大小 |
| `LIBCOREARGS_ONLY` | 无 | coclass 名字的子串匹配 —— 把屏幕上的一条发现切成最小复现 |
| `LIBCOREARGS_KINDS` | 无（全问） | `Integer,String` 只问这几种 kind，`all` 全问。有些 kind（尤其 `Interface`）运行时在到达被调方之前就把事处理掉了，滤掉它们才看得清别的 |

stdout 只有两句进度（`asking 1297 methods …` 与 `N calls made, M of them …`），
**每一条 FAULT 在 stderr**，形如 `FAULT <coclass> <接口>::<方法> …`。stderr 上还会有
运行时的日志（ZMQ 退出期那几句 `Context was terminated` 之类），数条数要按下前缀数：

```bash
LIBCOREARGS_ONLY=CStringWriter ./testBugHuntLibcoreArgs 2>&1 >/dev/null | grep '^FAULT'
```

---

## 5. 加一个 kind 或一种值之前要想清楚的两件事

**一、这份工具目前的 `faults` 不是 0，而是「已经找到的东西」的条数。**
所以它不能当套件的红绿灯用（§6），但非常适合当 A/B 的尺子 ——
**比的是同一个 `LIBCOREARGS_ONLY` 与同一个 `LIBCOREARGS_KINDS` 下的名单与条数**：

```bash
LIBCOREARGS_LIMIT=1500 ./testBugHuntLibcoreArgs 2>&1 >/dev/null \
    | grep -c '^FAULT'                                                     # 改之前
# 改一行 libcore
cd "$OUT_PATH" && make -j16 libcore \
  && cp "$OUT_PATH/libcore/src/libcore.so" "$BIN_PATH/libcore.so"
LIBCOREARGS_LIMIT=1500 ./testBugHuntLibcoreArgs 2>&1 >/dev/null \
    | grep -c '^FAULT'                                                     # 改之后
```

（stderr 上还混着运行时的日志，所以要按 `^FAULT` 数，不能数总行数。）

改过 libcore 源码以后必须 `make libcore` 并把 `.so` 拷到 `BIN_PATH` ——
只 `make comort` 会让你对着旧的 `.so` 做一整套 A/B（`make build_libcore` 也不会重链它）。

**二、判据只能是「调用者活着」这种没有人在替你担保的东西。**
不要顺手加「答案必须等于某个值」或者「ECode 必须是 NOERROR」—— 这些调用绝大多数
本应失败，把它们算成失败只是把这份名单糟蹋成噪声。

另外：动手修之前先用 `LIBCOREARGS_ONLY` 把那一条单独拎出来跑，确认它的复现与负载无关。
这条流程在 `docs/ai/testing.md` 里是通用的；这里唯一的区别是「每次调用都在一个自己的
子进程里」—— 样本之间不会互相污染，一条 `FAULT` 就是一条，不会串成别的东西。

---

## 6. 现在站在哪（写这份 README 那一刻的实测，release 树）

```
asking 1297 methods of libcore about what they were not given
3339 calls made, 170 of them answered by dying or never answering        # 走完，约半分钟
LIBCOREARGS_LIMIT=400  →   400 calls made,  34 answered by dying or never answering
LIBCOREARGS_LIMIT=1500 →  1500 calls made,  77 answered by dying or never answering
```

这 170 条按 coclass 数出来的前几名：

```
23 CJulianCalendar    23 CGregorian      16 CStringWriter   15 CStringBuilder
13 CStringBuffer      10 CProperties      9 CSimpleDateFormat  9 CDecimalFormat
 6 CRuntime            5 CBitSet          4 CZoneInfoWallTime  4 CVector
```

这些是**已经找到、尚无人修的东西**，形式已经是「谁 + 哪个参数 + 给了什么 + 以什么方式死」。
头几条是 `CStringWriter::Append`（第二个 `Integer` 给任何值时 SIGSEGV）与
`CThread::ParkFor` / `ParkUntil`（`Long` 给某些值时不回答）。

**因此它是红的，而它又登记在套件里。** 三件事任选其一，不要默默放着：

1. **把它从 `test/bug_hunting/CMakeLists.txt` 里注销**（源码留着，像 `dbusconn/`、`zmqpool/`
   那两个探针那样）—— 一份用于普查的工具在有发现时必然红，它不该占着套件的红灯；
2. 或者把 `EXPECT_EQ(0, faults)` 换成「名单与上一次的基线逐字相同」，让它成为一条回归守护；
3. 或者真去修 stderr 上那些名字 —— 修完它自然就绿了。

在那之前，每一次回归对比都以「同一限制下的条数与名单」为准，不要以套件颜色为准。
