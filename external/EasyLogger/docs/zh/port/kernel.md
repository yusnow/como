# EasyLogger Core Feature Porting Guide

---

## 1. Download the Source

[This link](https://github.com/armink/EasyLogger/archive/master.zip) downloads the source on GitHub directly. The software version is the `ELOG_SW_VERSION` macro in `\easylogger\inc\elog.h`. Git can also be used to clone the repository locally.

> Suggestion: click **Watch & Star** at the top right of the project page https://github.com/armink/EasyLogger. When the project is updated, a notification is sent by email.

If the GitHub download is too slow, use the download links of the project's repositories in China ([OSChina](https://git.oschina.net/Armink/EasyLogger/repository/archive?ref=master)|[Coding](https://coding.net/u/armink/p/EasyLogger/git/archive/master)).

## 2. Import into the Project

Before importing, open the [`\demo\`](https://github.com/armink/EasyLogger/tree/master/demo) folder and check whether a demo matches the project platform. If one does, skip chapters 2, 3, and 4. Set the parameters as required in chapter 5, then run and verify the demo. After verification passes, import the porting files from the demo into the project as described below.

- 1. Unpack the downloaded source package. The directory layout is roughly as follows:

|Source file                            |Description   |
|:------------------------------        |:----- |
|\easylogger\src\elog.c                 |Core feature source|
|\easylogger\src\elog_async.c           |Core feature asynchronous output mode source|
|\easylogger\src\elog_buf.c             |Core feature buffered output mode source|
|\easylogger\src\elog_utils.c           |EasyLogger utility helpers|
|\easylogger\port\elog_port.c           |EasyLogger porting interface for different platforms|
|\easylogger\plugins\                   |Plugin source directory|
|\docs\zh\                              |Directory of all Chinese documents|
|\demo\non_os\stm32f10x\                |Bare-metal demo for stm32f10x|
|\demo\os\linux\                        |Linux platform demo|
|\demo\os\windows\                      |Windows platform demo|
|\demo\os\rt-thread\stm32f10x\          |stm32f10x demo based on [RT-Thread](http://www.rt-thread.org/) (includes the Flash plugin demo)|


- 2. Copy the `\easylogger\` folder (the one that contains `inc`, `src`, and `port`) into the project;
- 3. Add `\easylogger\src\elog.c`, `\easylogger\src\elog_utils.c`, and `\easylogger\port\elog_port.c` to the project's compile sources (add elog_async.c and elog_buf.c only if needed);
- 4. Add the `\easylogger\inc\` folder to the compiler include-directory list;

## 3. Porting Interfaces

### 3.1 Port Initialization

EasyLogger port initialization. Initialize the resources required by the EasyLogger port.

```C
ElogErrCode elog_port_init(void)
```

### 3.2 Log Output Interface

The final interface where logs are output. Output to a terminal, a file, Flash, and similar destinations can be added here.

```C
void elog_port_output(const char *log, size_t size)
```

|Parameter                               |Description|
|:-----                                  |:----|
|log                                     |Log content|
|size                                    |Log size|

Example:
```c
void elog_port_output(const char *log, size_t size) {
    /* output to terminal */
    printf("%.*s", size, log);
    /* output to flash */
    elog_flash_write(log, size);
}
```

### 3.3 Lock Log Output

Lock the log output method so concurrent output stays correct. On an operating system, take a semaphore to lock. On bare metal, disable global interrupts to lock.

```C
void elog_port_output_lock(void)
```

### 3.4 Unlock Log Output

Pairs with the log output lock.

```C
void elog_port_output_unlock(void)
```

### 3.5 Get the Current Time

Returns the current time, which is shown in the log.

```C
const char *elog_port_get_time(void)
```

### 3.6 Get Process Information

Returns process information, which is shown in the log. (If there is none, return `""`.)

```C
const char *elog_port_get_p_info(void)
```

### 3.7 Get Thread Information

Returns thread information, which is shown in the log. (If there is none, return `""`.)

```C
const char *elog_port_get_t_info(void)
```

## 4. Set Parameters

When configuring, edit `elog_cfg.h` in the project and enable, disable, or modify the corresponding macros.

### 4.1 Output Switch

After it is enabled, logs are output. If it is disabled, all log output code is replaced with empty code.

- How to set it: enable or disable the `ELOG_OUTPUT_ENABLE` macro

### 4.2 Output Level

This is the static output level. After it is set, log output code below the current output level is replaced with empty code.

Output control order: `ELOG_OUTPUT_ENABLE (master switch) > ELOG_OUTPUT_LVL (static) > elog_set_filter (dynamic)`

- How to set it: change the value of the `ELOG_OUTPUT_LVL` macro

The available levels are:
```
/* output log's level */
#define ELOG_LVL_ASSERT                      0
#define ELOG_LVL_ERROR                       1
#define ELOG_LVL_WARN                        2
#define ELOG_LVL_INFO                        3
#define ELOG_LVL_DEBUG                       4
#define ELOG_LVL_VERBOSE                     5
```
### 4.3 Assert Switch

After it is enabled, assert checking is turned on. If it is disabled, all assert-check code is replaced with empty code.

- How to set it: enable or disable the `ELOG_ASSERT_ENABLE` macro

### 4.4 Buffer Size per Log Line

This setting decides the maximum number of characters in one log line. Unit: byte.

- How to set it: change the value of the `ELOG_LINE_BUF_SIZE` macro

### 4.5 Maximum Line-Number Length

Setting `5` is a reasonable choice. Set it from the maximum line number in your files. For example, if the maximum line number is `9999`, the maximum line-number length can be set to `4`.

- How to set it: change the value of the `ELOG_LINE_NUM_MAX_LEN` macro

### 4.6 Maximum Filter-Tag Length

The maximum length of the tag in a log and of the filter tag set by the user. Unit: byte.

- How to set it: change the value of the `ELOG_FILTER_TAG_MAX_LEN` macro

### 4.7 Maximum Filter-Keyword Length

The maximum length of the filter keyword the user can set. Unit: byte.

- How to set it: change the value of the `ELOG_FILTER_KW_MAX_LEN` macro

### 4.8  Maximum Number of Tag + Level Filters

The maximum number of modules (tags) that support dynamic log-level filtering. See `elog_set_filter_tag_lvl`.

- How to set it: change the value of the `ELOG_FILTER_TAG_LVL_MAX_NUM` macro

### 4.9 Newline

The newline can be customized for the usage scenario, for example `"\r\n"` or `"\n"`.

- How to set it: change the value of the `ELOG_NEWLINE_SIGN` macro

### 4.10 Color

> **Note**: define `ELOG_COLOR_ENABLE` before enabling the color feature.

Each log level has a default color. To change it, first look at the colors and font styles defined at the top of `elog.c`. The example below changes the `VERBOSE` level:

First select white as the foreground color, then black as the background color, and finally bold as the font style.

The resulting configuration is:

```
#define ELOG_COLOR_VERBOSE         (F_WHITE B_BLACK S_BOLD)
```

- How to set it: add and modify the value of the `ELOG_COLOR_VERBOSE` macro. Change the colors of the other levels in the same way.

### 4.11 Asynchronous Output Mode

After asynchronous output mode is enabled, the user application runs more efficiently. When the application outputs a log, it can return without waiting for the log to finish outputting.

- How to set it: enable or disable the `ELOG_ASYNC_OUTPUT_ENABLE` macro

#### 4.11.1 Highest Level for Asynchronous Log Output

A log is output asynchronously only when its level is lower than or equal to this level. Logs above this level are output synchronously, which is the default. This improves the real-time behavior of higher-level log output.

- Default level: `ELOG_LVL_ASSERT`. If this macro is not defined, the default value is used automatically.
- How to set it: change the value of the `ELOG_ASYNC_OUTPUT_LVL` macro

#### 4.11.2 Asynchronous Output Buffer Size

- Default size: `(ELOG_LINE_BUF_SIZE * 10)`. If this macro is not defined, the default value is used automatically.
- How to set it: change the value of the `ELOG_ASYNC_OUTPUT_BUF_SIZE` macro

#### 4.11.3 Asynchronous Line-by-Line Log Output

Asynchronous output keeps an internal buffer. If the logs accumulated in that buffer are output directly, the logs passed to the port output method (`elog_port_output`) are not in **line log** form (ending with a newline). Log analysis then cannot be done inside the port output method. After this feature is enabled, each call to the port output method is, as far as possible, given a line log.

- How to set it: enable or disable the `ELOG_ASYNC_LINE_OUTPUT` macro

#### 4.11.4 Enable the pthread Library

Asynchronous output mode uses the POSIX pthread library by default. If the platform supports pthread, this macro can be enabled. On platforms without pthread, disable this macro and implement the feature by following the asynchronous log output thread in `elog_async.c`.

- How to set it: enable or disable the `ELOG_ASYNC_OUTPUT_USING_PTHREAD` macro

### 4.12 Buffered Output Mode

After buffered output mode is enabled, if the buffer is not full, the user thread can return from log output without waiting for the log to finish outputting. When the log buffer becomes full, the user thread is occupied and every log in the buffer is output until the buffer is empty. A thread that is not outputting logs can also call `void elog_flush(void)`, for example from a timer, to output every log in the buffer until the buffer is empty.

- How to set it: enable or disable the `ELOG_BUFF_OUTPUT_ENABLE` macro

#### 4.12.1 Buffered Output Buffer Size

- Default size: `(ELOG_LINE_BUF_SIZE * 10)`. If this macro is not defined, the default value is used automatically.
- How to set it: change the value of the `ELOG_BUF_OUTPUT_BUF_SIZE` macro


## 5. Test and Verify

If `\demo\` contains a demo for the same platform as the project, build and run it and observe the result. The steps below are not needed.

Before each use, call `elog_init()` to initialize the EasyLogger library. After initialization succeeds, set the output format, filter level, assert hook, and similar options. Finally, call `elog_start()` to start EasyLogger. Otherwise EasyLogger does not start working. After it starts, connect a terminal to see the log output. The [log test function](https://github.com/armink/EasyLogger/blob/master/demo/os/windows/main.c#L76-L88) can be used as a reference and run as a check. If an error or assert occurs, check the port configuration and interfaces against the message.

A common initialization sequence is below ([view the source](https://github.com/armink/EasyLogger/blob/master/demo/os/windows/main.c)).
```c
/* close printf buffer */
setbuf(stdout, NULL);
/* initialize EasyLogger */
elog_init();
/* set EasyLogger log format */
elog_set_fmt(ELOG_LVL_ASSERT, ELOG_FMT_ALL);
elog_set_fmt(ELOG_LVL_ERROR, ELOG_FMT_LVL | ELOG_FMT_TAG | ELOG_FMT_TIME);
elog_set_fmt(ELOG_LVL_WARN, ELOG_FMT_LVL | ELOG_FMT_TAG | ELOG_FMT_TIME);
elog_set_fmt(ELOG_LVL_INFO, ELOG_FMT_LVL | ELOG_FMT_TAG | ELOG_FMT_TIME);
elog_set_fmt(ELOG_LVL_DEBUG, ELOG_FMT_ALL & ~ELOG_FMT_FUNC);
elog_set_fmt(ELOG_LVL_VERBOSE, ELOG_FMT_ALL & ~ELOG_FMT_FUNC);
/* start EasyLogger */
elog_start();
```
