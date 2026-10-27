# coding-rules.md —— 代码硬规则

这些是「一犯就出 bug」的规则，而且每一条下面都发生过一次真实事故。
你不确定时按原文先读一遍被点名的代码，再动手。

---

## 1. 不许丢弃别人的回答

```cpp
// 错：结果被丢，magicParcel 还没给初值
Integer magicParcel;
outParcel->ReadInteger(magicParcel);
if (magicParcel != RPC_MAGIC_NUMBER) { … }

// 对
Integer magicParcel = 0;
ECode ec = outParcel->ReadInteger(magicParcel);
if (FAILED(ec) || (magicParcel != RPC_MAGIC_NUMBER)) { … }
```

适用于：`IInterface::*`、`Read*`/`Write*`、`sscanf`/`fgets`、`pthread_*`、` factories 的返回。
历史事故：`CProxy` 回包 magic/uuid —— 拿栈上的残留去比，还把它当成「包里的数」打了出来；
`CStub::UnmarshalArguments` 曾经「记一条日志然后照常调用」→ 缺参数的请求照样被调用，用的是未初始化的值；
组答案时把 `Write*` 丢了（best-effort）→ 写失败照样回 `NOERROR`，半截的包发过去，
而对端按偏移读结果 —— 缺的那个值被读成它后面那个值的字节（2026-10-01 修，含 parcel 自身会把
「一个字节都没写」报成成功的那层，见 `rpc.md` §4 与 `known-issues.md` B2）。

**修完一处就全树搜同模式**（本文件里每一条 Fix 都是这么做的）：去搜 `->Read`、`->Write` 的裸调用，
看有没有人接收它的 `ECode`。

## 2. 局部变量要给初值

尤其是「接下来要去比较」的那些（magic、index、count、 statically declared structs）。
真事：`TotalCpuOccupy t;` 不初始化，加上 `sscanf` 的返回值被丢 → 一行里没有那四个数时，加出来的是栈上的残留。

## 3. 资源要成对

```text
fopen ↔ fclose（含早退路径！GetProcMem / GetProcVirtualmem 曾经在三条早退路径上没 fclose → FD 泄漏）
new ↔ delete 必须与 cdlc 生成的 CreateObject 是同一对方式（object-model.md §2）
进容器的每一份引用都要有出去的路（memory-and-concurrency.md §6）
```

## 4. 不许对 UUID/对象做类型双关

```cpp
*(Long*)&key.mData4        // 错：UUID 的对齐只有 4
*(uint128*)&cid.mUuid.mData1   // 错：UUID 的对齐不是 16
// 对：memcpy
```

`operator==` 也是用 `memcmp`，别自己写更快。理由见 `object-model.md` §5。

## 5. 「个数」与「字节」要分清

```text
Triple::mSize 是元素个数。字节数 = mSize * sizeof(kind)，kind 取自 triple.mType（数组自己说的），
同理：「第几个槽」这种数字要先问它是不是真的有（`da83fd5e`、`63559a3d`），详见 `design-decisions.md` §6 的 Invariant。
```

同理：「第几个槽」这种数字要先问它是不是真的有（`da83fd5e`、`63559a3d`）。

## 6. 读系统文件按名字，不按行号

```text
/proc/<pid>/status 里 VmRSS: / VmSize: 站在第几行随内核变（本机第 13/17 行是 NStgid / Kthread）。
按行号取的后果：虚拟内存把线程组 id 当 kB 报；驻留永远答 0。
/proc/<pid>/stat 同理且更隐蔽：第 2 个字段是进程名，写在括号里，名字内部可以含空格甚至含 ')'。
  必须「strrchr 到最后一个 ')'，再按字段数，不许按空格计数」——
  名字含 7 个空格时，CPU 时间那四个字段的位置上站的是 tty_nr/tpgid/flags/minflt
  （实测：一个自己花了 980 ms 的进程答成 41943950 ms）。
此外：%s 必须给宽度（%63s），unsigned 用 %u 而不是 %d，unsigned 相减可能下溢 —— 详见 runtime.md §6.2。
```

## 7. 并发

```text
· 惰性构建/初始化一律用独立的 std::atomic<bool> 标志（acquire / relaxed 复查 / release 写在最后一步之后）
· pthread_cond_timedwait 的 cond 时钟必须与 deadline 一致（pthread_condattr_setclock(CLOCK_MONOTONIC)）
· 超时返回要真的出来做事，不要回到同一个已过期的 deadline 上再等
· 静态单例用裸指针且不析构；要在静态析构期做事就用「同 TU 内、声明在之后的守卫对象」
· 不要给同一个 endpoint 加新的排他/全局锁（ZMQ REQ 的教训：要的是「每人一只 socket」，不是「大家排队」）
· 不要新起一个池 不要新加一把所有调用者都要抢的锁（一个共用字上的引用计数就是这样成为瓶颈的）
```

## 8. 可见性与导出

```text
release 树 -fvisibility=hidden：
· 跨库使用的类/函数要 COM_PUBLIC
· 把 Runtime 的 .cpp 编译进测试二进制时，那份源要单独加 -fvisibility=hidden（不然静态量被登记销毁两次 → 退出期 SEGV）
· 这类二进制里只能用导出的东西或纯 pthread（Mutex 不是 COM_PUBLIC）
```

## 9. 错误传播

```text
ECode / NOERROR / SUCCEEDED(ec) / FAILED(ec)；这个词里也有 `FAIL_RETURN(expr)` 之类的写法可用。
任何一个边界上 failed 都要往上传，不要「照常继续」。
ECode 的位布局（Facility / Namespace / Code）见 design-decisions §8。
```

## 10. 日志

```text
· Runtime 内部用 Logger::D/E/V/W/Log；宿主构建（PRODUCT=comotools）只能用 Logger_D 宏，不能直调 Logger::D
  （宿主构建不链 EasyLogger）
· 不要在热路径上加日志 —— 出货默认 DEBUG，每调用写一行曾经占掉一次 local RPC 的六成以上
· 日志走 stdout：量性能时留意（test/bench 把 stdout freopen 到 /dev/null 就是为了这个）
```

## 11. 风格（照着周围的写）

```text
· 4 空格缩进；函数的每个参数自带一行 /* [in] */ / /* [out] */ 注释，这是全树的统一形状
· 用 COMO 的类型别名（Integer / Boolean / Long / String / ECode），不要写 int / bool / std::string
· 新增的 gtest 用例名用一句完整的英文陈述（testing.md §3）
· 提交说明用中文，写清「改之前是什么样 / 证据 / 修了什么 / 加的用例怎么守」—— 这是近期的惯例，继续它
· 改自己的那一处即可，不要顺手重排别人的代码
· 表达式与语句的排版细节（else 换行、不许连等、比较加括号、for 的空格）见 §12
```

## 12. 排版：表达式与语句的形状

「照着周围的写」落到具体形状上的那几条。以下均为 Current：已在本树代码中执行过一遍，
样例见 `libcore/src/como/misc/FloatingDecimal.cpp`（全文件按本节套过一遍）。
**改一个文件时按同一把尺子把整个文件套完**，不要只改自己正在看的那一处。

### 12.1 `else` 另起一行

```cpp
// 错
if (...) {
    ...
} else if (...) {
    ...
} else {
    ...
}

// 对
if (...) {
    ...
}
else if (...) {
    ...
}
else {
    ...
}
```

`}` 之后换行再写 `else`，缩进与它配对的那个 `}` 对齐。行尾注释跟着 `else` 走：

```cpp
else {  // Normalize denormalized numbers.
```

### 12.2 一条语句只做一件事：不许连等

```cpp
// 错
high = low = false;

// 对（书写顺序与原式一致：原式先给 low 赋值）
low = false;
high = false;
```

### 12.3 `&&` / `||` 的每一个「比较运算」都加括号

```cpp
// 错
if (!isCompatibleFormat || decExp < -3 || decExp >= 8) {
while (q == U'9' && i > mFirstDigitIndex) {
for (i = 1; i < signifLength && nextShift >= 0; i++) {

// 对
if (!isCompatibleFormat || (decExp < -3) || (decExp >= 8)) {
while ((q == U'9') && (i > mFirstDigitIndex)) {
for (i = 1;  (i < signifLength) && (nextShift >= 0);  i++) {
```

- 只给比较运算（`==` `!=` `<` `<=` `>` `>=`）加括号；**布尔量本身与取反保持裸写**：
  `!high`、`round`、`sticky`、`!isCompatibleFormat`、`s.IsEmpty()`、`group1.Equals("-")`。
  所以 `while (!low && !high)`、`if ((q == 0) && !high)` 这样的形状是对的，不要去加。
- 加完超过 100 列就把条件拆行，运算符留在行尾、续行缩进对齐上一层的括号：

```cpp
if ((i < len) &&
    ((i != len - 1) ||
     ((in.GetChar(i) != U'f') && (in.GetChar(i) != U'F') &&
      (in.GetChar(i) != U'd') && (in.GetChar(i) != U'D')))) {
```

### 12.4 `for` 头部三段之间两个空格

```cpp
// 错
for (Integer i = 1; i < iDigits; i++) {

// 对
for (Integer i = 1;  i < iDigits;  i++) {
for (j = 0;  exp > 1;  j++, exp >>= 1) {   // 逗号属于同一段内部，后接一个空格
```

分号是段分隔符，用两个空格把它跟前后的表达式分开；逗号不是段分隔符，保持一个空格。
