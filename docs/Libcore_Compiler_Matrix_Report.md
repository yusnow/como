# COMO Libcore 编译器与优化级交叉验证报告（第二阶段 · 优先级 8）

State: **Current**（第一批：gcc -O2 / gcc -O3 / clang 三个新构建各跑一次全套；抓到 1 条 UB、1 条配置缺陷）

- 对象：HEAD `64ecbd26` + 本轮修复（工作区，未提交）
- 新增构建目标：`como_linux_x64_o2`、`como_linux_x64_o3`、`como_linux_x64_clang`
- 判据：同一份用例在每一棵树上都必须 0 失败；任何差异都要先定性为「UB」还是「实现假设」

---

## 1. 先修正的一件事：发布构建声称 -Os，实际是 -O3（B319）

改前 `out/target/como.linux.x64.rls/libcore/src/CMakeFiles/libcore.dir/flags.make`：

```text
CXX_FLAGS = ... -fvisibility=hidden -Os -O3 -DNDEBUG
```

工具链文件把优化级写在 `CMAKE_CXX_FLAGS` 里，而 `CMAKE_BUILD_TYPE=Release` 又会把
`CMAKE_CXX_FLAGS_RELEASE`（`-O3 -DNDEBUG`）接在后面；gcc 取最后一个，于是 `-Os` 是一句死话。

最小复现（同一段代码）：

```text
$ g++ -O3 -DNDEBUG -S d.cpp -o b.s
$ g++ -Os -O3 -DNDEBUG -S d.cpp -o a.s
$ cmp a.s b.s   ->  相同（-Os 没有任何作用）
$ g++ -Os -DNDEBUG -S d.cpp -o c.s
$ cmp c.s b.s   ->  不同（-Os 单独用是有作用的）
```

修法：优化级只写一处（`COMO_OPT_FLAG`，rls 默认 `-O3`，与原来事实上的级别相同），
`CMAKE_*_FLAGS_RELEASE` 只留 `-DNDEBUG`。改后 `flags.make` 是
`... -fvisibility=hidden -O3 -DNDEBUG`，**只有一个 -O**。

判据：rls 全套重跑与改前逐字相同（263 二进制 / 261 passed / 0 failed / 2 skipped / 4157 例），
说明这次改动不改变生成的代码。

## 2. 矩阵与结果

| 构建 | 编译器 | 优化级 | 目录 | 全套结果 |
|---|---|---|---|---|
| `como_linux_x64` | gcc 11.4 | -O3（修正后） | `out/target/como.linux.x64.rls` | **263 / 261 passed / 0 failed / 2 skipped / 4157 例** |
| `como_linux_x64_o2` | gcc 11.4 | -O2 | `...rls.o2` | **263 / 261 / 0 / 2 / 4157** |
| `como_linux_x64_clang` | clang 14 | -O3 | `...rls.clang` | **263 / 261 / 0 / 2 / 4157** |
| `como_linux_x64_aubsan` | gcc 11.4 | -O0 + ASan/UBSan | `...dbg.address-undefined` | 261 / 259 / 0 / 2 / 4159（排除两个 ASan 下超时的探针），报告 0 条 |

结论：**三套优化级/两套编译器在整套用例上答得完全一样**（例数、通过数、失败数逐项相同）。
这说明：现有用例没有踩到「优化级敏感」或「编译器差异」的行为，也说明这套代码在这两个维度上
目前是稳的 —— 但**不能**据此说没有 UB（见下）。

## 3. 编译器这一维抓到的真问题（B320）

clang 14 第一次全量构建在 `como/runtime/rpc/ZeroMQ/CZMQChannel.cpp` 与
`servicemanager/exe/linux/RpcOverZeroMQ.cpp` 上报了 6 处：

```text
error: cannot pass object of non-trivial type 'como::String' through variadic
function; call will abort at runtime [-Wnon-pod-varargs]
```

六处全部是 `Logger::E(tag, "... endpoint: %s", mServerName)` 这种写法。

**在 gcc 下它不是「没事」，而是「一直打错」**：用同样形状的非平凡类型做最小复现，
gcc 只给一句 `-Wformat` 警告，运行时把按不可见引用传进去的那个地址当字符串读，
打出来是乱码：

```text
$ g++ -O2 vp.cpp && ./vpg | cat -v
[^DM-0e^]M-sd]
```

也就是说这六条错误日志一直是坏的（它们只在 ZMQ socket 出错或收到坏服务名时走到，
平时看不见）。修法是把参数改成 `.string()`，六处。

判据：clang 全量构建改前 6 处 error、改后 0；clang 与 gcc 两棵树的全套结果逐字相同。

### 3.1 试过但没留下的：给 Logger 加 format 属性

给 `Logger::D/E/V/W` 与 `Log(level, tag, format, ...)` 加上
`__attribute__((format(printf, 2, 3)))` / `(printf, 3, 4)` 之后，gcc 一次报出 **904 条**
`-Wformat`，绝大多数是 `%d` 对 `como::TypeKind`、`%ld` 对 `como::Long`（`long long`）。
它们都是真的可变参数类型不匹配，但数量太大，属于另一批工作：要么逐条改成 `%lld` /
显式转换，要么先用一层宏统一。本轮只留下六处 `String` 的修复，属性这件事记在
known-issues 的 B320 条目里当下一批的入口。

## 4. 环境事实（会再遇到）

1. **冷树第一次 `make` 会在 `test/bench/libcore.cpp` 上失败（Error 255）**：cdlc 生成
   bench 的接口代码要读 `$BIN_PATH/libcore.so`，而冷树里它还没生成。再跑一次 `make` 就好。
2. **重新 `cmake .` 必须带上 `RPC_OVER_ZeroMQ_SUPPORT_Enable=enable`**，否则 ZeroMQ 源被
   从构建里摘掉，`comort.so` 从 1.7 MB 掉到 644 KB、服务起不来，整套 RPC 段报
   "did not come up"（本轮我自己踩了一次，重配重建后恢复）。判断方法：
   `nm -D comort.so | grep -ci zmq`（正常是四位数）。
3. clang 14 会把 `-Wnon-pod-varargs` 当**错误**，所以它是这一族缺陷最快的发现手段；
   gcc 侧要看到它只能靠 `-Wformat` + `__attribute__((format))`。
4. `-O2` 与 `-O3` 两棵树的用例数完全相同（4157），所以「例数不同」不能当作优化级差异的判据，
   要看具体的失败项。

## 5. 没有做的

| 项 | 原因 |
|---|---|
| `-Os` 构建 | 目标已就绪（`COMO_OPT=-Os`），本轮没跑；`-Os` 与 `-O3` 的差别主要在体积 |
| aarch64 / riscv64 / x32 / aarch32 | 需要交叉工具链与真机/模拟器，本轮只做宿主 x64 |
| ThinLTO | 需要改链接方式（`-flto`），本轮先把「编译器 × 优化级」这一层做完 |
| MSan（未初始化读） | 需要全部依赖（含 libstdc++）都带 MSan 编，本机不具备 |
| clang 的 `-Weverything` 裁剪 | 先只吃 `-Wnon-pod-varargs` 这一条（它是 UB），不引入大量风格警告 |

## 6. 结论

- 优化级与编译器这两个维度**没有行为差异**（三套全套结果逐字相同），这是好消息；
- 但编译器交叉验证仍然抓到一条真 UB（B320，六处），它同时暴露了「gcc 下日志一直打错」
  这个一直没人看见的后果；
- 顺带修正了发布构建的优化级声明（B319），现在「这棵树是什么级别」可以从 flags 直接回答。
