# comonitor

Poll COMO runtime monitoring data: query once, print the reply, wait, and query again, until you stop it.

Both paths use the same commands. The command bytes become a reply in exactly one place, `RuntimeMonitor::AnswerRtmCommand`:

* `-t zmq`: name a peer and query it (`IProxy::MonitorRuntime`). The peer that was queried is the one that replies. The reply does not say who sent it. The name is the one you passed in `--service`.
* `-t dbus`: the command is one signal (`COMO_Monitor_Command`), and the reply is another signal on the same bus (`COMO_Monitor_Answer`). Nothing is named. Every COMO process listening on the bus replies, and each reply carries its sender (`dbus_message_get_sender`), so the output includes `from :1.234`.

## Build

It builds with the rest of the tree. `tools/comonitor` is already listed in the top-level `CMakeLists.txt`:

```bash
source build/envsetup.sh
como_linux_x64                       # or como_linux_x64_aubsan
export RPC_OVER_ZeroMQ_SUPPORT_Enable=enable
cd $OUT_PATH && cmake . && make -j16 comonitor
```

The binary is `$BIN_PATH/comonitor`. It is not registered in `runAllTests.sh`, because the suite looks for binaries with `-name 'test*'`. It is a tool you run by hand.

## Run

```bash
# ZeroMQ: needs a servicemanager and a process that has already published the service
comonitor -t zmq -s rpcserviceZMQ -c cpu -i 1000

# ZeroMQ: recording on, read the calls the service side wrote
comonitor -t zmq -s rpcserviceZMQ -c dump-server -i 500

# D-Bus: needs another end that is listening (see below). Whoever is listening on the bus replies
comonitor -t dbus -c cpu -i 1000

# Query once and stop
comonitor -t dbus -c log -n 1
```

`--serve` makes this process the replying half. On `COMO_Monitor_Command` it replies with its own monitoring data.
The smallest two-end run:

```bash
comonitor --serve &                  # replier
comonitor -t dbus -c cpu -i 500      # querier
```

Options (`-h` lists them as well):

| Option | Default | Meaning |
| --- | --- | --- |
| `-t, --transport <zmq\|dbus>` | `dbus` | which path to use |
| `-c, --command <name>` | `cpu` | what to read |
| `-x, --text <text>` | the text that comes with the command | for commands queried by name, query with different text |
| `-i, --interval <ms>` | `1000` | how often to query |
| `-n, --count <n>` | `0` (do not stop) | how many queries |
| `-w, --timeout <ms>` | `1000` | how long to wait for one reply (dbus only) |
| `-f, --format <text\|hex>` | `text` | how to display the reply |
| `-s, --service <name>` | `rpcserviceZMQ` | zmq: which service to query |
| `-e, --endpoint <name=url>` | none | zmq: name an endpoint first (repeatable) |
| `--serve` | | dbus: be the replying half |
| `-v, --verbose` | | do not suppress runtime logs |

## Commands

| Name | What the reply is |
| --- | --- |
| `cpu` | an `RTM_CpuMemoryStatus`: CPU percent, bytes allocated, bytes free |
| `log` | what `RuntimeMonitor_Log(object)` wrote (text) |
| `como-log` | what `Logger` wrote (text) |
| `export` | objects this process has published to the service (text) |
| `import` | objects this process holds that live elsewhere (text) |
| `invoke-server` | one record of a call this process served (binary, one record at a time) |
| `invoke-client` | one record of a call this process sent |
| `dump-server` | every served-call record, all at once (text, JSON) |
| `dump-client` | every call record this process sent (text, JSON) |
| `activate` | tell that peer to start writing call records (meaningful for zmq only) |
| `deactivate` | tell it to stop |

`invoke-server`, `invoke-client`, and `dump-*` read a queue, and a record is gone once it has been read. Two readers on the same queue each see only their own share. `invoke-*` returns one record at a time, so `-i` is what keeps the tool reading.

## Where the two paths differ

* **`activate` / `deactivate` are meaningful for zmq only.** They query the channel: they ask the peer to record calls that pass through this channel. They do not query those queues. `AnswerRtmCommand` returns `E_NOT_IMPLEMENTED` for them, which means it sends no reply. A dbus query for them is always "nobody replied".
* **The zmq path has to name its endpoints first.** The runtime does not know any names on its own. A name that was never passed to `AddZeroMQEndpoint` means "no such service". The tool names three by default (`localhost`, `Service1`, `ServiceManager`). Add others with `-e <name>=tcp://<host>:<port>`.
* **The zmq path needs servicemanager.** `GetRemoteService` asks it for the name. Without it, the first query reports `no service named ...`, and the tool then stops. It does not keep querying every few hundred milliseconds.
* **The dbus path needs someone listening.** Nobody listening is "nobody replied", and that looks the same as an empty queue. This half of the bus sends a reply only when the command succeeds. Failure is silence. The querier still prints one line for "nothing came back", so the query does not look as if it was never sent.
* **The first query is retried** (20 times, 300 ms apart). The peer's match rule may not be installed yet, and that send is dropped. Every later query is sent once.
* **When the queue is empty:** `dump-*` replies `[]`. `invoke-*` replies an ECode (`E_OUT_OF_MEMORY_ERROR`, which is how the current code says "no record was produced"), not "no reply".

## Output

```
[14:03:12.653] invoke-server from rpcserviceZMQ   201 byte(s)
      at 14:03:12.531   call      coclass http://como.org/.../RPCTestUnit.so 7db0959e-...
      interface afa187cf-...   method 4   object 108187259855960   id 2344265339967111168   parcel 28 B
```

The time at the start of each line is when the tool read the record, not the time stored in the record. The record's time is the `at` on the following line.
`-f hex` prints the reply as bytes, whatever was queried.

## Places in the code worth knowing

* `RTM_CpuMemoryStatus` and `RTM_InvokeMethod` are both `#pragma pack(4)`. A `Long` stands at byte 4, not on an 8-byte alignment. Every field is copied out and then read. An address inside the reply is never used as a struct.
* `coclassID.mCid` in `RTM_InvokeMethod` stores an offset from the start of the record, not a pointer. `RuntimeMonitor::DeserializeRtmInvokeMethod` turns that offset back into a pointer. This tool copies the record first and passes the copy, so the function rewrites the copy in this process.
* The dbus half uses two `dbus_bus_get_private()` connections: one only sends commands, one only receives replies. A connection does not receive signals it sent itself, and the connection from `dbus_bus_get()` is shared by the process, so other code also takes messages out of it.
* The receiving connection must call `dbus_bus_add_match` first. Otherwise it receives nothing and waits quietly until timeout.
