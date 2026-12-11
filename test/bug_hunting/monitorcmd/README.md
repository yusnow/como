# monitorcmd — the monitor's commands, asked by what they do

## 1. It asks the half the other probes did not ask

What `test/bug_hunting/monitor` asks about is the **records** the monitor writes: the shape of a call, the ComponentID inside it, and the parcel that was cut short. What is asked here is the monitor's **commands themselves**:

```
RTM_CommandType::CMD_BY_STRING                     text commands: RtmLog / ComoLogger /
                                                   ExportObject / ImportObject
CMD_Server_Activate_InvokeMethod   0x0101          the client tells the server to start recording calls
CMD_Server_Deactivate_InvokeMethod 0x0102          tell the server to stop
CMD_Server_InvokeMethod            0x0103          fetch one record from the server
CMD_Server_Dump_InvokeMethod       0x0104          print the server's records as text
CMD_Client_*                       0x02xx          the same set, asked of this side
CMD_Server_CpuMemoryStatus         0x0301
```

The end-to-end cases of the two cross-process switches (`CMD_Server_Activate/Deactivate_InvokeMethod`) are in `test/runtime/rpc/clientMonitor` (in the suite it is paired with `serviceZMQ/testRPCZmqSrv`, and the service is started by the suite itself): **judged by effect, not by the answer** — a command answering NOERROR shows nothing. The criterion is "a call made after it is turned on leaves a record, and a call made after it is turned off leaves nothing", and both ends are drained first, and it is checked first that they really are empty when it has not been turned on.

## 2. Why this binary has to stand on its own

The monitor **starts the first time it is asked** (`RuntimeMonitor::StartMonitorOnce()`). Before it starts, the log and the two queues do not yet exist. To ask "in a process that has never been asked, how is a command answered", there has to be a process that has not touched the monitor before this runs — so this kind is placed in a binary that contains only itself, and it is the first case in the file. Asked after some other probe, the monitor would already have been started by then, and what got asked would not be that thing.

## 3. What each of the six cases asks

| Case | What it asks |
|---|---|
| `AskedBeforeAnythingHasAskedItForAnything` | When the monitor has not yet been asked anything: a monitored method (`RuntimeMonitor_Log`) is called once first, and then `RtmLog` and `CMD_Server_Dump_InvokeMethod` are asked — reading something that does not exist is not allowed |
| `ACommandItDoesNotAnswerIsRefused` | Six commands it does not handle (two server-side switches and four client commands among them) must be **refused**, and must not answer NOERROR plus an empty answer |
| `WhatWasWatchedComesBackWhenItIsAskedFor` | What `RuntimeMonitor_Log` wrote, `RtmLog` can ask back |
| `WhatWasLoggedWhileItRanComesBackWhenItIsAskedFor` | What `RuntimeMonitor::WriteLog` wrote, `ComoLogger` can ask back, and it is **the whole of it** |
| `TheObjectsItKnowsOfAreAnsweredFor` | `ExportObject` / `ImportObject` / a name nobody recognizes: all of them can be answered, and the answer is text that has its ending |
| `AServerCommandOverDBusIsRefusedAndNotPretended` | A server-side command handed to the DBus channel: either it is really delivered to the peer, or it tells the truth that it cannot be sent — answering NOERROR plus an empty answer is not allowed |

## 4. What it found (all of it was changed in another commit)

* **`RuntimeMonitor_Log()` asks reflection about itself**: the `this` in `reflHelpers::intfGetObjectInfo((IInterface*)this, ...)` is this monitor itself, not any object — the first line of reflection is `IObject::Probe(intf)->…`, so **any method monitored by `RuntimeMonitor_Log()` crashes as soon as it is entered** (running this case in-process gives rc=139). The fix: the object being monitored is passed in by the macro (`RuntimeMonitor_Log(this)`); if it cannot be passed in, only the method name is recorded.
* **The answer from RtmLog / ComoLogger is only one byte**: `CircleBuffer::ReadString()` reads the bytes into the place the String was asked to reserve in advance, and **does not tell the String that it has grown**, so `GetByteLength()` is still 0, and the command copies one byte out by `0 + 1` — whoever receives it and reads it as a C string reads past the end. The fix: construct the answer from the byte count that ReadString returns (each entry in the log carries its own trailing zero byte, and only this count knows how long it is). Before the change `RtmLog` answered 1 byte; after the change, 136 bytes.
* **A command that is not handled answers NOERROR plus an empty answer**: the switch in `RuntimeMonitorMsgProcessor` has no default. Six commands go in, and what comes out is "done". The fix: the default records one line and refuses.
* **The command does not start the monitor itself**: the header says "the command starts it before reading the queue", and the implementation does not do that. It relies on the ZMQ side to do it instead. The fix: when a command comes in, it calls `StartMonitorOnce()` itself first.
* **An empty promise on the DBus channel**: `CDBusChannel::MonitorRuntime` is `return NOERROR;`, and it does nothing. The caller cannot tell "done, and there is nothing to say" from "it was never sent out". The fix: answer `E_UNSUPPORTED_OPERATION_EXCEPTION`. **This path really does not exist on DBus yet** (the method calls are only Release / ReleaseObject / GetComponentMetadata / Invoke / IsPeerAlive). Actually opening it needs a new method, which is a protocol change, and it was not done here.

## 5. How to run

```bash
cd "$OUT_PATH" && make -j16 testBugHuntMonitorCmd
cd test/bug_hunting/monitorcmd
export LD_LIBRARY_PATH="$OUT_PATH:$OUT_PATH/system:$BIN_PATH"
./testBugHuntMonitorCmd
```

It does not need servicemanager, and it does not need a ZMQ server. Commands are handed, in-process, directly to `RuntimeMonitor::RuntimeMonitorMsgProcessor` (those six commands exist only when `RPC_OVER_ZeroMQ_SUPPORT` is compiled in; without it, these cases are not compiled).

The two cross-process cases need a service:

```bash
# the suite itself starts the pair: runtime/rpc/serviceZMQ/testRPCZmqSrv +
#                    runtime/rpc/clientMonitor/testMonitorZmqCli
./tools/runAllTests.sh -t como_linux_x64 -f clientMonitor
```

Note that they depend on the preceding `TestGetRPCService` to obtain the service (every case in this binary is written that way). Running with `--gtest_filter` alone does not obtain the service.
