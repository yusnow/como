# stm32f10x RT-Thread demo

---

## 1. Introduction

Log output is tested through the `test_elog()` function in `app\src\app_task.c`. Asynchronous output mode is enabled by default. Connect a terminal to control log output and the filters.

## 2. How to Use

Connect the computer terminal to the demo's serial port 1. Serial settings: 115200 8 1 N. The terminal can then take the common commands mentioned in the "2.6 Demo" GIF, as follows:

### 2.1 Core Features

- 1. elog: enable or disable log output. `elog on` enables it, `elog off` disables it (hint: when too much log output makes it hard to type a test command, disable log output first);
- 2. elog_lvl: set the filter level (0-5);
- 3. elog_tag: set the filter tag. After `elog_tag` plus the tag to filter, a log is output only when its tag contains the filter tag. With no arguments, the filter tag is cleared;
- 4. elog_kw: set the filter keyword. After `elog_kw` plus the keyword to filter, a log is output only when **all of its content** contains the filter keyword. `elog_kw` with no arguments clears the filter keyword.

### 2.2 Flash Log (save logs to Flash)

Buffer mode is enabled in `components\easylogger\plugins\flash\elog_flash_cfg.h`. Logs are written to Flash only when the buffer is full.

- 1. elog_flash read: read every log stored in Flash;
 - 1.1. elog_flash read xxxx: read the most recently saved xxxx bytes of logs;
- 2. elog_flash flush: immediately save every log in the buffer to Flash (note: this works only when buffering is enabled);
- 3. elog_flash clean: erase every log saved in Flash. Logs still in the buffer are cleared as well.

## 3. File (and Folder) Description

- `components\easylogger\port\elog_port.c` porting reference for the core features
- `components\easylogger\plugins\flash\elog_flash_port.c` porting reference for Flash Log
- `RVMDK` holds the Keil project files
- `EWARM` holds the IAR project files

## 4. Other Features

- 1. Added hook functions for RTT assertions and hardware exceptions, so that when the system or MCU hits an exception, the error log can still be output and saved to Flash. See `rtt_user_assert_hook` and `exception_hook` in `app\src\app_task.c`.
- 2. Added a hook for EasyLogger assertions, so that when the system hits an exception, the error log can still be output and saved to Flash. See `elog_user_assert_hook` in `app\src\app_task.c`.
