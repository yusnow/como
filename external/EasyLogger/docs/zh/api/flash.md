# EasyLogger Flash Plugin API

---

Every Flash plugin API is declared in [`\easylogger\plugins\flash\elog_flash.h`](https://github.com/armink/EasyLogger/blob/master/easylogger/plugins/flash/elog_flash.h). This page is long. Use **CTRL+F** to search.

> Suggestion: click **Watch & Star** at the top right of the project page https://github.com/armink/EasyLogger. When the project is updated, a notification is sent by email.

## 1. User Interfaces

### 1.1 Initialization

Initialize the EasyLogger Flash plugin. The APIs below can be used only after initialization.

> Note: plugin initialization must come after core-feature initialization.

```
ElogErrCode elog_flash_init(void)
```

### 1.2 Output the Log Stored at a Given Position in Flash

How the log is output depends on the user's port interface `elog_flash_port_putput`. See the Flash plugin porting guide ([`\docs\zh\port\flash.md`](https://github.com/armink/EasyLogger/blob/master/docs/zh/port/flash.md)). The demo on the project home page outputs to the console.

```
void elog_flash_output(size_t pos, size_t size)
```

|Parameter                               |Description|
|:-----                                  |:----|
|pos                                     |Index of the stored log position (starting from 0)|
|size                                    |Log size, unit: bytes|

### 1.3 Output Every Log Stored in Flash

```
void elog_flash_output_all(void)
```

### 1.4 Output the Most Recently Stored Logs in Flash

```
void elog_flash_output_recent(size_t size)
```

|Parameter                               |Description|
|:-----                                  |:----|
|size                                    |Log size, unit: bytes|

### 1.5 Write a Log to Flash

This method can be placed in the core log-output port interface `elog_port_output`, so every log is saved to Flash automatically.

```
void elog_flash_write(const char *log, size_t size)
```

|Parameter                               |Description|
|:-----                                  |:----|
|log                                     |Log content|
|size                                    |Log size, unit: bytes|

### 1.6 Clear Every Log in Flash

> Note: if the Flash plugin has buffer mode enabled, logs in the buffer are cleared as well.

```
void elog_flash_clean(void)
```

### 1.7 Enable/Disable the Flash Log Lock

The default state is enabled. After the system or MCU enters an exception and an exception log must be output, the Flash log lock must be disabled so the exception log can be output normally.

```
void elog_flash_lock_enabled(bool enabled)
```

|Parameter                               |Description|
|:-----                                  |:----|
|enabled                                 |true: enable, false: disable|

Example:

```c
/* EasyLogger assert hook */
static void elog_user_assert_hook(const char* ex, const char* func, size_t line) {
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

### 1.8 Save Every Log in the Buffer to Flash

> Note: this function can be used only when the Flash plugin has buffer mode enabled. In non-buffered mode, calling `elog_flash_write()` saves the log immediately.

```
void elog_flash_flush(void);
```

## 2. Configuration

See the `Set Parameters` section in the EasyLogger Flash plugin porting guide ([`\docs\zh\port\flash.md`](https://github.com/armink/EasyLogger/blob/master/docs/zh/port/flash.md)).
