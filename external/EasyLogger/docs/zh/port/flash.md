# EasyLogger Flash Plugin Porting Guide

---

## 1. Preparation

Before using the Flash plugin, make sure the EasyLogger core features have already been ported into the project ([porting document](https://github.com/armink/EasyLogger/blob/master/docs/zh/port/kernel.md)). Then confirm that the downloaded source contains the `\easylogger\plugins\flash` folder. That folder holds all of the Flash plugin source.

## 2. Import into the Project

Only the RT-Thread demo for the STM32F10x platform uses the Flash plugin. If the project matches that demo platform, skip chapters 2, 3, and 4. Set the parameters as required in chapter 5, then run and verify the demo. After verification passes, import the porting files from the demo into the project as described below.

- 1. Open the `\easylogger\plugins\flash` folder. Its files are:

|Source file                            |Description   |
|:------------------------------        |:----- |
|elog_flash.c                           |Flash plugin source|
|elog_flash.h                           |Flash plugin header|
|elog_flash_cfg.h                       |Flash plugin configuration header|
|elog_flash_port.c                      |Flash plugin porting file|


- 2. Copy every file under `\easylogger\plugins\flash` into the project;
- 3. Add `elog_flash.c` and `elog_flash_port.c` to the project's compile sources;
- 4. Add the folder that contains the plugin to the compiler include-directory list;

## 3. Porting Interfaces

### 3.1 Port Initialization

Flash plugin port initialization. Initialize the resources required by the Flash plugin port.

```C
ElogErrCode elog_flash_port_init(void)
```

### 3.2 Output Interface after a Log Is Read from Flash

After a log is read from Flash, `elog_flash_outout()`, `elog_flash_outout_all()`, and `elog_flash_outout_recent()` call this port interface to display it. Output to a terminal, the network, and similar destinations can be added here.

```C
void elog_flash_port_output(const char *log, size_t size)
```

|Parameter                               |Description|
|:-----                                  |:----|
|log                                     |Log content|
|size                                    |Log size|

Example:
```c
void elog_flash_port_output(const char *log, size_t size) {
    /* output to terminal */
    rt_kprintf("%.*s", size, log);
}

```
### 3.3 Resource Synchronization Lock - Lock

Lock writes of logs into Flash so concurrent writes stay correct. On an operating system, take a semaphore to lock. On bare metal, disable global interrupts to lock.

```C
void elog_flash_port_lock(void)
```

### 3.4 Resource Synchronization Lock - Unlock

Pairs with the lock function.

```C
void elog_flash_port_unlock(void)
```
## 4. Set Parameters

When configuring, edit `elog_flash_cfg.h` in the project and enable, disable, or modify the corresponding macros.

### 4.1 Buffer Mode
    
After it is enabled, logs that need to be written to Flash are stored in a RAM buffer first. When the buffer is full, every log in the buffer is written to Flash automatically. If it is disabled, every log is written to Flash immediately when it is output.

- Default state: enabled
- How to set it: enable or disable the `ELOG_FLASH_USING_BUF_MODE` macro

#### 4.1.1 Buffer Size

This setting takes effect only after buffer mode is enabled. Unit: byte.

- How to set it: change the value of the `ELOG_FLASH_BUF_SIZE` macro

## 5. Test and Verify

Before each use, the core features must already be initialized. Then call `elog_flash_init()` to initialize the Flash plugin. After initialization succeeds, call `elog_start()` to start EasyLogger. The APIs built into the Flash plugin can then be used for testing. For the RT-Thread demo, follow [these command requirements](https://github.com/armink/EasyLogger/tree/master/demo/os/rt-thread/stm32f10x#22-flash-log将日志保存到flash中), connect the finsh serial port, and enter finsh commands to test.

Taken from the initialization sequence in the RT-Thread demo on STM32 ([view the full source](https://github.com/armink/EasyLogger/blob/master/demo/os/rt-thread/stm32f10x/app/src/app_task.c)):
```c
/* Initialize EasyFlash and EasyLogger */
if ((easyflash_init() == EF_NO_ERR)&&(elog_init() == ELOG_NO_ERR)) {
    /* Set the log format */
    elog_set_fmt(ELOG_LVL_ASSERT, ELOG_FMT_ALL & ~ELOG_FMT_P_INFO);
    elog_set_fmt(ELOG_LVL_ERROR, ELOG_FMT_LVL | ELOG_FMT_TAG | ELOG_FMT_TIME);
    elog_set_fmt(ELOG_LVL_WARN, ELOG_FMT_LVL | ELOG_FMT_TAG | ELOG_FMT_TIME);
    elog_set_fmt(ELOG_LVL_INFO, ELOG_FMT_LVL | ELOG_FMT_TAG | ELOG_FMT_TIME);
    elog_set_fmt(ELOG_LVL_DEBUG, ELOG_FMT_ALL & ~(ELOG_FMT_FUNC | ELOG_FMT_P_INFO));
    elog_set_fmt(ELOG_LVL_VERBOSE, ELOG_FMT_ALL & ~(ELOG_FMT_FUNC | ELOG_FMT_P_INFO));
    /* Set the EasyLogger assert hook */
    elog_assert_set_hook(elog_user_assert_hook);
    /* Initialize the EasyLogger Flash plugin */
    elog_flash_init();
    /* Start EasyLogger */
    elog_start();
    /* Set the hardware exception hook provided by RT-Thread */
    rt_hw_exception_install(exception_hook);
    /* Set the RT-Thread assert hook */
    rt_assert_set_hook(rtt_user_assert_hook);
}
```
