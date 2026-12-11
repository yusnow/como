# EasyLogger

---

# 1. Introduction

[EasyLogger](https://github.com/armink/EasyLogger) is an ultra-lightweight (ROM<1.6K, RAM<0.3K), high-performance C/C++ log library. It suits resource-sensitive software projects, such as IoT products, wearable devices, and smart-home devices. Compared with well-known C/C++ log libraries such as log4c and zlog, EasyLogger is simpler and exposes fewer interfaces, so it is quick to start using. More practical features can be added dynamically as plugins.

## 1.1 Main Features

- User-defined output methods (for example: terminal, file, database, serial port, 485, Flash...);
- Log content can include level, timestamp, thread information, process information, and more;
- Log output is designed to be thread-safe, and supports **asynchronous output** and **buffered output** modes;
- Supports multiple operating systems ([RT-Thread](http://www.rt-thread.org/), UCOS, Linux, Windows...), and also bare-metal platforms;
- Logs support **RAW format** and **hexdump**;
- Dynamic filtering by **tag**, **level**, and **keyword**;
- Each log level can be shown in a different color;
- Highly extensible: new features can be added as plugins.

> Terms:
>
> - 1. RAW format: the original log, not passed through formatting.
> - 2. Tag: a label set on logs that need to be printed, grouped by file, module, function, and similar criteria, so logs can be classified.

## 1.2 Plugins

- 1. Flash: uses the Flash operation interfaces from the [EasyFlash](https://github.com/armink/EasyFlash) library. No file system is required; logs are stored in Flash directly.
- 2. File: file rotation, circular file saving, and other features related to file log output.
- 3. More to come...

## 1.3 Star & Fork

More plugins will follow. Designs and implementations of more practical plugins and features are welcome, to improve EasyLogger together **([Github](https://github.com/armink/EasyLogger)|[OSChina](http://git.oschina.net/armink/EasyLogger)|[Coding](https://coding.net/u/armink/p/EasyLogger/git))**. If this open-source project is useful, click **Star** at the top right of the [project page](https://github.com/armink/EasyLogger), and recommend it to others who need it.

# 2. Usage

### 2.1 Parameter Configuration

EasyLogger has these attributes: filter method, output format, and output switch.

- Filtering supports tag, level, and keyword;
- Log output can be turned on or off dynamically;
- Dynamic and static output levels can be set
  - Static: the first-level switch, applied at compile time through a macro;
  - Dynamic: the second-level switch, applied at runtime through an API.

> Note: parameter configuration and output method are currently a singleton. The whole program supports only one configuration. In this mode the software stays simple, but complex output methods are not supported.

### 2.2 Output Levels

Following Android Logcat, the highest level is 0 (Assert) and the lowest is 5 (Verbose).

```
0.[A]: Assert
1.[E]: Error
2.[W]: Warn
3.[I]: Info
4.[D]: Debug
5.[V]: Verbose
```

#### 2.2.1 Print Logs in Multiple Colors

The default color of each level is shown below. Colors and font styles of each level can also be set separately in `elog_cfg.h`.

![TextColor](https://raw.githubusercontent.com/armink/EasyLogger/master/docs/zh/images/TextColor.png)

### 2.3 Output Filtering

Filtering by **level, tag, and keyword** is supported. When there is a lot of log content, filtering locates logs faster and keeps them readable. For more filter settings and details, read [`\docs\zh\api\kernel.md`](https://github.com/armink/EasyLogger/blob/master/docs/zh/api/kernel.md).

Note: RAW-format and hexdump-format logs do not support tag or keyword filtering.

### 2.4 Output Format

Supported format fields: level, time, tag, process information, thread information, file path, line number, and function name. Each priority level can set its output format independently.

### 2.5 Output Methods

A user port can support any output method. New features that a particular output method may require are implemented as plugins, for example file rollover and Flash log retrieval. More plugins will be open-sourced later. A short comparison of some output methods:

- Terminal: convenient for live viewing; it does not store logs;
- File and Flash: both store logs, so historical logs can be reviewed. The file method needs a file system. The Flash method fits small embedded devices that have no file system.

### 2.6 Demo

### 2.6.1 Core Features

The figure below shows commands entered in a terminal to control log output and filter settings. It presents the EasyLogger core features more directly.

- Demo path: [`\demo\os\rt-thread\stm32f10x\`](https://github.com/armink/EasyLogger/tree/master/demo/os/rt-thread/stm32f10x)
- API document: [`\docs\zh\api\kernel.md`](https://github.com/armink/EasyLogger/blob/master/docs/zh/api/kernel.md)
- Porting document: [`\docs\zh\port\kernel.md`](https://github.com/armink/EasyLogger/blob/master/docs/zh/port/kernel.md)

![easylogger](https://raw.githubusercontent.com/armink/EasyLogger/master/docs/zh/images/EasyLoggerDemo.gif)

### 2.6.2 Flash Log (Save Logs to Flash)

The figure shows logs printed on the console and stored in Flash. After a restart, the previously saved logs are read, and then the Flash logs are cleared.

- Demo path: [`\demo\os\rt-thread\stm32f10x\`](https://github.com/armink/EasyLogger/tree/master/demo/os/rt-thread/stm32f10x)
- API document: [`\docs\zh\api\flash.md`](https://github.com/armink/EasyLogger/blob/master/docs/zh/api/flash.md)
- Porting document: [`\docs\zh\port\flash.md`](https://github.com/armink/EasyLogger/blob/master/docs/zh/port/flash.md)

![FlashLog](https://raw.githubusercontent.com/armink/EasyLogger/master/docs/zh/images/LogDemo.gif)

### 2.6.2 File Log (Save Logs to a File)

Through the FIle plugin, logs can be saved to files automatically. Each file can have a size limit. When that size is exceeded, a new file is created to store logs.

# 3. Documents

See the files under [`\docs\zh\`](https://github.com/armink/EasyLogger/tree/master/docs/zh). Read the **documents** before porting and using the library.

# 4. Later Work

- [x] Flash storage: add log store and read functions in [EasyFlash](https://github.com/armink/EasyFlash), so EasyLogger connects to it directly. Logs can then be stored more easily **without a file system**, and historical logs can be retrieved;
- [ ] Configuration file: a configuration file on a file system;
- [x] File rotation: on a file system, rotate files by capacity and separate them by time;
- [ ] Log assistant: a cross-platform log assistant for Linux, Windows, and Mac. Open it to view, filter (regular expressions supported), sort, and save logs. Frontend: [HTML5](https://zh.wikipedia.org/wiki/HTML5) + [Bootstrap](https://github.com/twbs/bootstrap) + [AngularJS](https://angularjs.org/) + [NW.js](http://www.oschina.net/p/nwjs). Backend: [Rust](https://github.com/rust-lang/rust) + [iron](https://github.com/iron/iron) + [rust-websocket](https://github.com/cyderize/rust-websocket) + [serial-rs](https://github.com/dcuddeback/serial-rs);
- [x] Asynchronous output: log output and user code are currently synchronous. That keeps the software simple and avoids log overwrite, but on platforms with slow output, adding logging slows the software down. An **asynchronous output** mode will be added later, and keyword filtering can be done in that path as well;
- [ ] Arduino: add an Arduino library and provide a demo;

# 5. License

MIT Copyright (c) armink.ztl@gmail.com
