# EasyLogger Core Feature API

---

Every core API is declared in [`\easylogger\inc\elog.h`](https://github.com/armink/EasyLogger/blob/master/easylogger/inc/elog.h). This page is long. Use **CTRL+F** to search.

> Suggestion: click **Watch & Star** at the top right of the project page https://github.com/armink/EasyLogger. When the project is updated, a notification is sent by email.

## 1. User Interfaces

### 1.1 Initialization

Initialize the EasyLogger core features. The APIs below can be used only after initialization.

```
ElogErrCode elog_init(void)
```

### 1.2 Start

**Note**: after initialization, the start method must be called or logs are not output.

```
void elog_start(void)
```

### 1.3 Output Logs

The log levels, from highest to lowest, are:

```
Level  ID   Description
0      [A]  Assert
1      [E]  Error
2      [W]  Warn
3      [I]  Info
4      [D]  Debug
5      [V]  Verbose
```

#### 1.3.1 Output a Basic Log

The log output methods for every level are below. Each level has two short forms. Choose either one.

```c
#define elog_assert(tag, ...) 
#define elog_a(tag, ...) //Short form 1: LOG_TAG must be filled in on each call
#define log_a(...)       //Short form 2: LOG_TAG is already defined at the top of the file and does not need to be filled in before use

#define elog_error(tag, ...)
#define elog_e(tag, ...)
#define log_e(...)

#define elog_warn(tag, ...)
#define elog_w(tag, ...)
#define log_w(...)

#define elog_info(tag, ...)
#define elog_i(tag, ...)
#define log_i(...)

#define elog_debug(tag, ...)
#define elog_d(tag, ...)
#define log_d(...)

#define elog_verbose(tag, ...)
#define elog_v(tag, ...)
#define log_v(...)
```

|Parameter                               |Description|
|:-----                                  |:----|
|tag                                     |Log tag|
|...                                     |Variadic arguments, the same as the arguments of `printf`; put the log to output here|

**Tip 1**: for each source file, a log tag can be defined above the include of `elog.h`, according to the module's function, as shown below. The short-form APIs such as `log_x`, which do not take a tag, can then be used directly.

```c
//WiFi protocol handling (source file /wifi/proto.c)
#define LOG_TAG    "wifi.proto"

#include <elog.h>

log_e("I am a wifi.proto log");
```

```C
//WiFi data packing (source file /wifi/package.c)
#define LOG_TAG    "wifi.package"

#include <elog.h>

log_w("I am a wifi.package log");
```

```C
//CAN command parsing (source file /can/disp.c)
#define LOG_TAG    "can.disp"

#include <elog.h>

log_w("I am a can.disp log");
```

**Tip 2**: to limit the log output level by module and submodule scope, define the following macros in the module header as shown below:

```C
/**
 * Log default configuration for EasyLogger.
 * NOTE: Must defined before including the <elog.h>
 */
#if !defined(LOG_TAG)
    #define LOG_TAG                    "xx"
#endif
#undef LOG_LVL
#if defined(XX_LOG_LVL)
    #define LOG_LVL                    XX_LOG_LVL
#endif
```

XX is the abbreviation of the module name. This block must be defined before `elog.h`, or it has no effect. The **benefit** is that if a source file in the module does not define TAG, it automatically uses the TAG defined in this block. `XX_LOG_LVL` can also be configured in the header, so only logs at this priority or higher are output. `XX_LOG_LVL` can be left undefined, in which case logs of every level are output. If it is defined as the ASSERT level, only assert messages remain.
This gives log configuration and control at every stage of **source file -> submodule -> module -> EasyLogger global**. During debugging, viewing the log of any stage, or adjusting the log level of one stage, is straightforward and improves debugging flexibility and efficiency.

#### 1.3.2 Output a RAW-Format Log

```
void elog_raw(const char *format, ...)
```
|Parameter                               |Description|
|:-----                                  |:----|
|format                                  |Format string, like the first argument of `printf`|
|...                                     |Variadic arguments|

### 1.4 Assert

#### 1.4.1 Use an Assert

EasyLogger's built-in assert can be used directly in user software. If the assert expression is false, it outputs the assert message and stays in `while(1)`, or it runs the assert hook. See [`elog_assert_set_hook`](#142-set-the-assert-hook) for how to set the hook.

```
#define ELOG_ASSERT(EXPR)
#define assert(EXPR)   //short form
```

|Parameter                               |Description|
|:-----                                  |:----|
|EXPR                                    |Expression|

#### 1.4.2 Set the Assert Hook

The default assert hook is empty. After an assert hook is set, it runs automatically when the condition in `ELOG_ASSERT(EXPR)` is not met. See the example in the previous section for how to define and use an assert hook.

```c
void elog_assert_set_hook(void (*hook)(const char* expr, const char* func, size_t line))
```

|Parameter                               |Description|
|:-----                                  |:----|
|hook                                    |Assert hook|

### 1.5 Log Output Control

#### 1.5.1 Enable/Disable Log Output

```
void elog_set_output_enabled(bool enabled)
```
|Parameter                               |Description|
|:-----                                  |:----|
|enabled                                 |true: enable, false: disable|

#### 1.5.2 Get the Log Enable State

```
bool elog_get_output_enabled(void)
```

#### 1.5.3 Enable/Disable the Log Output Lock

The default state is enabled. After the system or MCU enters an exception and an exception log must be output, the log output lock must be disabled so the exception log can be output normally.

```
void elog_output_lock_enabled(bool enabled)
```

|Parameter                               |Description|
|:-----                                  |:----|
|enabled                                 |true: enable, false: disable|

Example:

```c
/* EasyLogger assert hook */
static void elog_user_assert_hook(const char* ex, const char* func, size_t line) {
    /* Disable asynchronous output (method provided by the asynchronous output module) */
    elog_async_enabled(false);
    /* Disable the log output lock */
    elog_output_lock_enabled(false);
    /* Disable the sync lock built into the EasyLogger Flash plugin (method provided by the Flash plugin) */
    elog_flash_lock_enabled(false);
    /* Output the assert message */
    elog_a("elog", "(%s) has assert failed at %s:%ld.\n", ex, func, line);
    /* Save every log in the buffer to Flash (method provided by the Flash plugin) */
    elog_flash_flush();
    while(1);
}
```

### 1.6 Log Format and Style

#### 1.6.1 Set the Log Format

Each level can have its own log output format. The order of the output fields is fixed. Each field can only be turned on or off. The fields are: level, tag, time, process information, thread information, file path, line number, and function name.

> Note: the default is RAW format

```
void elog_set_fmt(uint8_t level, size_t set)
```

|Parameter                               |Description|
|:-----                                  |:----|
|level                                   |Level|
|set                                     |Format set|

Example:

```c
/* Assert: output every field */
elog_set_fmt(ELOG_LVL_ASSERT, ELOG_FMT_ALL);
/* Error: output level, tag, and time */
elog_set_fmt(ELOG_LVL_ERROR, ELOG_FMT_LVL | ELOG_FMT_TAG | ELOG_FMT_TIME);
/* Warn: output level, tag, and time */
elog_set_fmt(ELOG_LVL_WARN, ELOG_FMT_LVL | ELOG_FMT_TAG | ELOG_FMT_TIME);
/* Info: output level, tag, and time */
elog_set_fmt(ELOG_LVL_INFO, ELOG_FMT_LVL | ELOG_FMT_TAG | ELOG_FMT_TIME);
/* Debug: output every field except the function name */
elog_set_fmt(ELOG_LVL_DEBUG, ELOG_FMT_ALL & ~ELOG_FMT_FUNC);
/* Verbose: output every field except the function name */
elog_set_fmt(ELOG_LVL_VERBOSE, ELOG_FMT_ALL & ~ELOG_FMT_FUNC);
```

#### 1.6.2 Enable/Disable Log Color

Log color distinguishes each level by color. Color is off by default. See the `Set Parameters` section in the EasyLogger Porting Guide for how to change log colors.

```
void elog_set_text_color_enabled(bool enabled)
```

|Parameter                               |Description|
|:-----                                  |:----|
|enabled                                 |true: enable, false: disable|

#### 1.6.3 Find the Log Level

Find the level of a log inside the log text. On success, returns that log level. On failure, returns -1.

> **Note**: when using this function, the configured format of every level must have log-level output enabled, or an assert fails.

```
int8_t elog_find_lvl(const char *log)
```

|Parameter                               |Description|
|:-----                                  |:----|
|log                                     |Log buffer to search|

#### 1.6.4 Find the Log Tag

Find the tag of a log inside the log text. On success, returns the log tag and the tag length. On failure, returns NULL.

> **Note**: when using this function, the configured format for that level must have log-tag output enabled, or an assert fails. The configured log tag **must not contain spaces**, or the search fails.

```
const char *elog_find_tag(const char *log, uint8_t lvl, size_t *tag_len)
```

|Parameter                               |Description|
|:-----                                  |:----|
|log                                     |Log buffer to search|
|lvl                                     |Level of the log to search|
|tag_len                                 |Length of the tag that was found|

### 1.7 Filter Logs

#### 1.7.1 Set the Filter Level

The default filter level is 5 (Verbose). It can be set to any level. After a higher priority is set, logs of a lower priority are not output. For example, if the current filter priority is set to 3 (Warn), only logs at Warn, Error, and Assert are output.

```
void elog_set_filter_lvl(uint8_t level)
```

|Parameter                               |Description|
|:-----                                  |:----|
|level                                   |Level|

#### 1.7.2 Set the Filter Tag

The default filter tag is an empty string (`""`), which means no filtering. The tag of the log being output is matched against the filter tag as a string. If the log tag contains the filter tag, that log is output. For example, if the filter tag is WiFi, logs whose tags contain the text WiFi (WiFi.Bsp, WiFi.Protocol, Setting.Wifi) are output.

>Note: RAW-format logs do not support tag filtering

```
void elog_set_filter_tag(const char *tag)
```

|Parameter                               |Description|
|:-----                                  |:----|
|tag                                     |Tag|

#### 1.7.3 Set the Filter Keyword

The default filter keyword is an empty string (""), which means no filtering. The log being output is searched for the keyword. If it contains the keyword, output is allowed.

> Note: on a low-end MCU, leave keyword filtering off (the default is no filtering). Adding keyword filtering greatly reduces log output efficiency. When logs need to be viewed in real time, it is easier to filter keywords on the host-side tool, so this function is unnecessary once the later cross-platform log assistant is finished.

```
void elog_set_filter_kw(const char *keyword)
```

|Parameter                               |Description|
|:-----                                  |:----|
|keyword                                 |Keyword|

#### 1.7.4 Set the Filter

After the filter is set, only logs that meet the filter are output. See the three sections above for how to set each parameter.

```
void elog_set_filter(uint8_t level, const char *tag, const char *keyword)
```

|Parameter                               |Description|
|:-----                                  |:----|
|level                                   |Level|
|tag                                     |Tag|
|keyword                                 |Keyword|

#### 1.7.3 Filter by Module Level

A **module** here means a group of log code that shares the same tag. Sometimes one module's log output level must be changed dynamically at runtime.

```
void elog_set_filter_tag_lvl(const char *tag, uint8_t level);
```

|Parameter                               |Description|
|:-----                                  |:----|
|tag                                     |Log tag|
|level                                   |Log level to set|

The `level` parameter can take the following values:

|**Level**              |**Name**            |
| --------------------- | ---------------- |
| ELOG_LVL_ASSERT        | Assert           |
| ELOG_LVL_ERROR         | Error            |
| ELOG_LVL_WARNING       | Warning          |
| ELOG_LVL_INFO          | Info             |
| ELOG_LVL_DEBUG | Debug            |
| ELOG_LVL_VERBOSE | Verbose |
| ELOG_FILTER_LVL_SILENT | Silent (stop output) |
| ELOG_FILTER_LVL_ALL    | All              |

Function calls are shown below:

| Function        | Function call            |
| ---------------- | ------------------------------ |
| Turn off every log of the `wifi` module  | `elog_set_filter_tag_lvl("wifi", ELOG_FILTER_LVL_SILENT);` |
| Turn on every log of the `wifi` module       | `elog_set_filter_tag_lvl("wifi", ELOG_FILTER_LVL_ALL);` |
| Set the `wifi` module log level to Warn | `elog_set_filter_tag_lvl("wifi", ELOG_LVL_WARNING);` |

### 1.8 Buffered Output Mode

#### 1.8.1 Enable/Disable Buffered Output Mode

```
void elog_buf_enabled(bool enabled)
```
|Parameter                               |Description|
|:-----                                  |:----|
|enabled                                 |true: enable, false: disable|


#### 1.8.2 Output Every Log in the Buffer

In buffered output mode, this method outputs every log in the buffer until the buffer is empty.

```
void elog_flush(void)
```

### 1.9 Asynchronous Output Mode

#### 1.9.1 Enable/Disable Asynchronous Output Mode

```
void elog_async_enabled(bool enabled)
```
|Parameter                               |Description|
|:-----                                  |:----|
|enabled                                 |true: enable, false: disable|

#### 1.9.2 Get Logs in Asynchronous Output Mode

In asynchronous output mode, if the pthread library is not started, an extra thread is required to output logs asynchronously. This method gets a log of the given length from the asynchronous output buffer. If the requested length is smaller than the length already in the log buffer, only the existing length is returned.

```C
size_t elog_async_get_log(char *log, size_t size)
```

|Parameter                               |Description|
|:-----                                  |:----|
|log                                     |Log content taken out|
|size                                    |Size of the log to take out|

#### 1.9.3 Get a Line Log in Asynchronous Output Mode (Ending with a Newline)

Getting a line log in asynchronous mode is similar to getting a log directly in 1.9.2, except the log content must be a **line log** (ending with a newline). That makes later line-by-line log analysis easier. If the requested length is smaller than the length already in the log buffer, only the length of the line log in the buffer is returned. If the buffer contains no line log, the returned log is not guaranteed to be a line log.

```C
size_t elog_async_get_line_log(char *log, size_t size)
```

|Parameter                               |Description|
|:-----                                  |:----|
|log                                     |Line-log content taken out|
|size                                    |Size of the line log to take out|

## 2. Configuration

See the `Set Parameters` section in the EasyLogger Porting Guide ([`\docs\zh\port\kernel.md`](https://github.com/armink/EasyLogger/blob/master/docs/zh/port/kernel.md)).
