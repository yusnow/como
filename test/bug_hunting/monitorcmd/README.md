# monitorcmd —— 监视器的命令，按它做的事来问

## 1. 它问的是别的探针没问的那一半

`test/bug_hunting/monitor` 问的是监视器写下的**记录**：一个调用的长相、里头的
ComponentID、被打断的包。这里问的是监视器的**命令本身**：

```
RTM_CommandType::CMD_BY_STRING                     文本命令：RtmLog / ComoLogger /
                                                   ExportObject / ImportObject
CMD_Server_Activate_InvokeMethod   0x0101          客户端让服务端开始记录调用
CMD_Server_Deactivate_InvokeMethod 0x0102          让服务端停
CMD_Server_InvokeMethod            0x0103          取一条服务端的记录
CMD_Server_Dump_InvokeMethod       0x0104          把服务端的记录打成文本
CMD_Client_*                       0x02xx          同一套，问的是自己这一侧
CMD_Server_CpuMemoryStatus         0x0301
```

跨进程那两个开关（`CMD_Server_Activate/Deactivate_InvokeMethod`）的端到端用例在
`test/runtime/rpc/clientMonitor`（套件里它与 `serviceZMQ/testRPCZmqSrv` 配对，服务是
套件自己拉起来的）：**按效果判，不按回答判** —— 命令答 NOERROR 什么也说明不了，
判据是「打开之后的一次调用留下记录、关掉之后的一次调用什么都不留」，并且两头都
先排空、先看没开时确实是空的。

## 2. 这个二进制为什么要单独一个

监视器是**第一次被问到才启动**的（`RuntimeMonitor::StartMonitorOnce()`），启动之前
日志与两个队列都还不存在。要问「一个从没被问过的进程里，命令是怎么被回答的」，
就必须有一个进程在跑它之前没碰过监视器 —— 所以这一类放在一个只有它自己的二进制
里，并且是文件里的第一例。放在别的探针后面问，那时它早就被启动了，问到的就不是
那件事了。

## 3. 六例各问什么

| 用例 | 问的是什么 |
|---|---|
| `AskedBeforeAnythingHasAskedItForAnything` | 监视器还没被问过时：一个被监视的方法（`RuntimeMonitor_Log`）先被调用一次，然后问 `RtmLog` 与 `CMD_Server_Dump_InvokeMethod` —— 不许读不存在的东西 |
| `ACommandItDoesNotAnswerIsRefused` | 六个它并不处理的命令（含两个服务端开关、四个客户端命令）必须被**拒**，不许答 NOERROR 加一个空回答 |
| `WhatWasWatchedComesBackWhenItIsAskedFor` | `RuntimeMonitor_Log` 写下的东西，`RtmLog` 问得回来 |
| `WhatWasLoggedWhileItRanComesBackWhenItIsAskedFor` | `RuntimeMonitor::WriteLog` 写下的东西，`ComoLogger` 问得回来，而且是**整段** |
| `TheObjectsItKnowsOfAreAnsweredFor` | `ExportObject` / `ImportObject` / 一个没人认识的名字：都答得出来，答的是有结尾的文本 |
| `AServerCommandOverDBusIsRefusedAndNotPretended` | 一个服务端的命令交给 DBus 通道：要么真送到对端，要么说实话送不到 —— 不许答 NOERROR 加空回答 |

## 4. 它找到的（都在另一个提交里改掉了）

* **`RuntimeMonitor_Log()` 拿自己去问反射**：`reflHelpers::intfGetObjectInfo((IInterface*)this, ...)`
  里的 `this` 是这个监视器自己，不是任何对象 —— 反射第一句就是 `IObject::Probe(intf)->…`，
  于是**任何被 `RuntimeMonitor_Log()` 监视的方法一进去就崩**（进程内跑这一例 rc=139）。
  改法：被监视的对象由宏传进来（`RuntimeMonitor_Log(this)`），传不进来就只记方法名。
* **RtmLog / ComoLogger 的回答只有一个字节**：`CircleBuffer::ReadString()` 是把字节读进
  String 让人先预留的地方，**没有告诉 String 它变长了**，于是 `GetByteLength()` 还是 0，
  命令按 `0 + 1` 拷一个字节出去 —— 拿到的人按 C 字符串去读它就越界了。改法：按
  ReadString 返回的字节数来构造回答（日志里每条自带结尾的零字节，只有这个数知道
  它有多长）。改前 `RtmLog` 答 1 字节，改后 136 字节。
* **不处理的命令答 NOERROR 加空回答**：`RuntimeMonitorMsgProcessor` 的 switch 没有
  default，六个命令进去，出来的是「办好了」。改法：default 里记一条并拒绝。
* **命令自己不启动监视器**：头文件写着「命令在读队列之前会先启动它」，实现里没做，
  靠的是 ZMQ 那一侧替它做。改法：命令进来自己先 `StartMonitorOnce()`。
* **DBus 通道的空头承诺**：`CDBusChannel::MonitorRuntime` 是 `return NOERROR;`，什么
  也没做。调用方分不出「办好了、没什么可说」和「根本没送出去」。改法：答
  `E_UNSUPPORTED_OPERATION_EXCEPTION`。**DBus 上确实还没有这条通路**（方法调用只有
  Release / ReleaseObject / GetComponentMetadata / Invoke / IsPeerAlive 几个），要真
  开通需要一个新方法，属于协议改动，没有在这里做。

## 5. 怎么跑

```bash
cd "$OUT_PATH" && make -j16 testBugHuntMonitorCmd
cd test/bug_hunting/monitorcmd
export LD_LIBRARY_PATH="$OUT_PATH:$OUT_PATH/system:$BIN_PATH"
./testBugHuntMonitorCmd
```

不需要 servicemanager，不需要 ZMQ 的服务端；命令是直接在进程内交给
`RuntimeMonitor::RuntimeMonitorMsgProcessor` 的（那六个命令要 `RPC_OVER_ZeroMQ_SUPPORT`
编进来才有，没有时这些用例不编）。

跨进程那两例要服务：

```bash
# 套件自己会配对拉起：runtime/rpc/serviceZMQ/testRPCZmqSrv +
#                    runtime/rpc/clientMonitor/testMonitorZmqCli
./tools/runAllTests.sh -t como_linux_x64 -f clientMonitor
```

注意它们依赖前面的 `TestGetRPCService` 拿到服务（这个二进制里每一例都是这么写的），
单独 `--gtest_filter` 跑会拿不到服务。
