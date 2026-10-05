# comonitor

一直读 COMO 运行时的监视数据：问一次，把回答打出来，隔一会儿再问，直到你让它停。

两条路都走同一套命令（命令字节怎么变成回答，在 `RuntimeMonitor::AnswerRtmCommand`
里只有一份）：

* `-t zmq`：按名字点名问一个 peer（`IProxy::MonitorRuntime`）。谁被问到谁回答，
  回答里没有"是谁"这回事 —— 名字是你自己给的（`--service`）。
* `-t dbus`：命令是一条信号（`COMO_Monitor_Command`），回答是同一条总线上的另一个信号
  （`COMO_Monitor_Answer`）。不点名：总线上每个在听的 COMO 进程都回答，每条回答都带
  发送者（`dbus_message_get_sender`），所以输出里会有 `from :1.234`。

## 怎么编

它跟着整棵树编（`tools/comonitor` 已经登记在最外层 `CMakeLists.txt`）：

```bash
source build/envsetup.sh
como_linux_x64                       # 或 como_linux_x64_aubsan
export RPC_OVER_ZeroMQ_SUPPORT_Enable=enable
cd $OUT_PATH && cmake . && make -j16 comonitor
```

产物在 `$BIN_PATH/comonitor`。它没有注册进 `runAllTests.sh`（套件按 `-name 'test*'`
找二进制），是一个手跑的工具。

## 怎么跑

```bash
# ZeroMQ：需要一个 servicemanager 与一个已经把服务放上去的进程
comonitor -t zmq -s rpcserviceZMQ -c cpu -i 1000

# ZeroMQ：开着记录，读服务那边写下的调用
comonitor -t zmq -s rpcserviceZMQ -c dump-server -i 500

# D-Bus：需要一个在听的另一端（见下），总线上谁在听谁回答
comonitor -t dbus -c cpu -i 1000

# 只问一次就好
comonitor -t dbus -c log -n 1
```

`--serve` 让它做**回答**那一半（收到 `COMO_Monitor_Command` 就回答自己的监视数据）。
最小的两端对跑：

```bash
comonitor --serve &                  # 回答方
comonitor -t dbus -c cpu -i 500      # 问方
```

选项（`-h` 也列一遍）：

| 选项 | 默认 | 说什么 |
| --- | --- | --- |
| `-t, --transport <zmq\|dbus>` | `dbus` | 走哪条路 |
| `-c, --command <name>` | `cpu` | 读什么 |
| `-x, --text <text>` | 命令自带的 | 按名字问的那几条命令，用别的文本去问 |
| `-i, --interval <ms>` | `1000` | 多久问一次 |
| `-n, --count <n>` | `0`（不停） | 问几次 |
| `-w, --timeout <ms>` | `1000` | 一次回答等多久（只管 dbus） |
| `-f, --format <text\|hex>` | `text` | 回答怎么显示 |
| `-s, --service <name>` | `rpcserviceZMQ` | zmq：问哪个服务 |
| `-e, --endpoint <name=url>` | 无 | zmq：先给一个端点起个名字（可多次） |
| `--serve` | | dbus：做回答那一半 |
| `-v, --verbose` | | 不压运行时的日志 |

## 命令

| 名字 | 回答是什么 |
| --- | --- |
| `cpu` | 一个 `RTM_CpuMemoryStatus`：cpu 百分比、已分配、空闲 |
| `log` | `RuntimeMonitor_Log(object)` 写下的东西（文本） |
| `como-log` | `Logger` 写下的东西（文本） |
| `export` | 这个进程在服务的对象（文本） |
| `import` | 这个进程拿着的（别处的）对象（文本） |
| `invoke-server` | 一条**被服务**的调用记录（二进制记录，一次一条） |
| `invoke-client` | 一条**本进程发出**的调用记录 |
| `dump-server` | 所有被服务的调用记录，一次全给（文本，JSON） |
| `dump-client` | 所有本进程发出的调用记录（文本，JSON） |
| `activate` | 让那个 peer 开始写调用记录（zmq 才有意义） |
| `deactivate` | 让它停 |

`invoke-server` / `invoke-client` / `dump-*` 读的是队列，**读走就没了**：同一个队列
有两个人在读，各自只能看到自己那一份。`invoke-*` 一次只给一条，所以 `-i` 才是让它
一直读的意思。

## 两边不一样的地方

* **`activate` / `deactivate` 只有 zmq 有意义**。它们是问**通道**的（让对端把经过这条
  通道的调用写下来），不是问那几条队列的；`AnswerRtmCommand` 对它们答
  `E_NOT_IMPLEMENTED`，也就是**不回答** —— 所以走 dbus 问它们永远是"没人回答"。
* **zmq 那条路要先把端点起好名字**。运行时自己不知道任何名字，`AddZeroMQEndpoint`
  给的名字不存在就是"没这个服务"。工具默认起了三个（`localhost` / `Service1` /
  `ServiceManager`），另外的用 `-e <name>=tcp://<host>:<port>` 给。
* **zmq 那条路要有 servicemanager**。`GetRemoteService` 是去它那里问名字的；没有它，
  第一次问就报 `no service named ...`，工具随后自己停下来（不会再每几百毫秒问一次）。
* **dbus 那条路要有人在听**。没人听就是"没人回答"，这与"队列里没有东西"长得一样 ——
  总线这一半只在命令办成了才发回答，办不成就是沉默。问方会把"什么都没回来"也打成一行，
  不会让你以为那次没问出去。
* **第一次问会重试**（20 次 × 300 ms）。对端的 match rule 可能还没加上，那一发就丢了；
  之后的每次只发一次。
* **队列空的时候**：`dump-*` 回答 `[]`；`invoke-*` 回答一个 ECode
  （`E_OUT_OF_MEMORY_ERROR`，这是"一条记录都没做出来"在现在代码里的说法），不是"没回答"。

## 输出

```
[14:03:12.653] invoke-server from rpcserviceZMQ   201 byte(s)
      at 14:03:12.531   call      coclass http://como.org/.../RPCTestUnit.so 7db0959e-...
      interface afa187cf-...   method 4   object 108187259855960   id 2344265339967111168   parcel 28 B
```

每一行前面是**读到它的时刻**（不是记录里的时间，记录里的时间在后面那行的 `at` 里）。
`-f hex` 就把回答按字节打出来，不管问的是什么。

## 代码里几处值得知道的地方

* `RTM_CpuMemoryStatus` 与 `RTM_InvokeMethod` 都是 `#pragma pack(4)`：一个 `Long` 站在
  第 4 字节上，不是 8 对齐的。所以每个字段都是**拷出来再读**，从不拿回答里的地址直接
  当 struct 用。
* `RTM_InvokeMethod` 里的 `coclassID.mCid` 存的是**从记录开头起算的偏移**，不是指针：
  `RuntimeMonitor::DeserializeRtmInvokeMethod` 把它换回指针，这个工具先拷一份再交给它，
  所以它翻的是本进程自己那份拷贝。
* dbus 这一半用**两条** `dbus_bus_get_private()` 连接：一条只发命令，一条只收回答
  —— 一条连接收不到自己发出去的信号，而且 `dbus_bus_get()` 给的是进程共享的那一条，
  别人也会从里面取消息。
* 收的那条连接必须先 `dbus_bus_add_match`，否则什么也收不到，只会安静地等到超时。
