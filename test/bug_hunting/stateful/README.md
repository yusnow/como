# stateful —— 一段故事讲完之后，容器还在不在它该在的地方

## 1. 它问的是别的探针问不到的问题

同层那几个探针（`collections`、`core`、`nio`…）问的都是「这一次调用」，
`libcoreargs` 问的是「每个参数在最坏的值上」。它们都很好，也都各有自己的盲处：**一个容器
不只是「每次调用各自答得对」，它是这些调用留下的那个状态**；而容器里的错，往往只在某一段
特定的故事里才看得见 —— 先插到末尾，再删掉一个里面有两个的值，然后问一个在上一步之前是
对的、现在已经不对的下标。

所以这里做的是：对一个容器讲一段随机故事（几百到几千步），旁边放一份「它现在该是什么」的
模型（`std::vector` / `std::map`），**每一步之后**都问一次两者是否还说同样的话。不是故事
讲完才问一次 —— 走错了又碰巧走回来的状态一样是错，而走错了没走回来的，早一步抓住就早一
步知道是哪一步弄的。

## 2. 判据：每一步都对一遍，而不是最后对一次

每步之后要比的东西（少了哪一样，这个探针就白跑了）：

| 问法 | 判据 |
|---|---|
| 有多少个 | `GetSize` == 模型的大小 |
| 是不是空的 | `IsEmpty` == 模型是不是空 |
| 第 i 个是什么 | `Get(i)` == 模型第 i 个，从头到尾每一个 |
| 某个值在不在、在第几位 | `Contains` / `IndexOf` / `LastIndexOf` == 模型 |
| 它有哪几个键（map） | `GetKeySet` 的个数与逐个走出来的键 |
| 空位与空值 | 「没有这个键」和「有这个键、下面什么都没有」必须分得开 |

最后一条是最容易被混掉的一条：这两种「什么都没有」对 `Get` 来说是同一个回答（空对象），
只有 `ContainsKey` 能把它们分开。所以它靠 `ContainsKey` 判「在不在」，靠 `Get` 判「是
什么」。

## 3. 故事里都做了什么

列表（ArrayList、Vector）：

* 追加 / 在某个下标插入 / 改某个下标 / 删某个下标 / 删某个值；
* 下标**故意**取不在里面的：`-1`、`size+1`、`Integer` 的最小值与最大值 —— 这些必须被拒，
  而拒掉之后一样东西都不许动；
* 切一片出来（`SubList`），两头同样故意取反的、越界的；
* 走一遍（迭代器）：每个正好一次、顺序一致，**而且会停下来**（走不完的遍历是没人要的）；
* 把自己加给自己（`AddAll(自己)`）：一边读一边写，要么做完、里面正好两份，要么被拒；
* 放进「什么都没有」的元素：它也是一个元素，和「这个位置不在表里」是两回事。

映射（HashMap、TreeMap）：

* 反复 put 同一个键（覆盖）、`PutIfAbsent`、删键、取值、`ContainsKey` / `ContainsValue`；
* 放「什么都没有」的值：键在，下面什么都没有；
* 放「什么都没有」的键：HashMap 收下一个（和 Java 一样），TreeMap 拒（0x80010102）——
  两者都是能用的回答，不许半收不收；
* 走一遍键集合。

另外一例只讲 `Vector::SetSize`：负数与顶到 `Integer` 上界的数被拒、变小留下前几个、变大
补出来的是空位、归零之后问任何一个都是被拒。

## 4. 怎么跑

```bash
cd "$OUT_PATH" && make -j16 testBugHuntStateful
cd test/bug_hunting/stateful
export LD_LIBRARY_PATH="$OUT_PATH:$OUT_PATH/system:$BIN_PATH"

./testBugHuntStateful                          # 约 1 秒
STATEFUL_SEED=90210 ./testBugHuntStateful      # 讲指定的那一段故事
STATEFUL_SEED=90210 STATEFUL_STEPS=20000 ./testBugHuntStateful   # 讲长一点
```

种子是打在 stdout 上的（`STATEFUL_SEED=…`），所以任何一次发现都能靠种子再拿出来 —— 这不是
「随机跑跑」，是「可复现的随机」。默认种子 `20261004`，默认 3000 步。

## 5. 它找到了什么

* **`CoreUtils::Unbox()` 的五个标量重载读空指针**。同一个文件里 `Unbox(ICharSequence*)`
  与 `Unbox(IArray*)` 都问过「有没有东西」，只有 `Char / Boolean / Integer / Long / Double`
  这五个拿到就读。于是「容器里放了一个什么都没有的元素」→ 走一遍 → `Unbox(nullptr)` →
  SIGSEGV。改法与那两个重载一致：没有东西就用「什么都没有」这个值作答。
  回归用例在 `test/bug_hunting/core` 的 `CoreUtilsUnbox.NothingHandedOverIsAnsweredWithNothing`；
  改之前它 SIGSEGV（rc=139），改之后 43 例全过。
* 除此之外：ArrayList / Vector / HashMap / TreeMap 在 7 个种子 × 2500 步的故事里，一步一步
  都对得上 —— 切片、遍历、自我添加、空键空值、覆盖与 `PutIfAbsent`，没有再找到第二处。

## 6. 它覆盖不到的地方（用它的人要知道）

* **只讲了这四种**：LinkedList、Stack、HashSet、Hashtable、TreeSet 一个都还没讲；
* **没有并发**：故事是单线程讲的。多线程下的容器是另一类问题（另见 `concurrency/`）；
* **没有 RPC**：这里的容器都是本地对象，proxy/stub 那一层的序列与反序列化在 `rpcproto/`；
* **模型是「照 Java 的语义」写的**，两处已经按 COMO 的实际回答对过（空键、`PutIfAbsent`
  遇上空值）。发现不一致时先问「是模型写错了还是实现错了」，不要直接改判据。
