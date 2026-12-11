# stm32f10x bare-metal demo

---

## 1. Introduction

Log output is tested through the `test_elog()` function in `app\src\app.c`.

### 1.1 How to Use

Connect the computer terminal to the demo's serial port 1. Serial settings: 115200 8 1 N. The demo's log output is then visible on the terminal.

> Note: if a terminal cannot be connected, a debugger can be connected to the demo board instead, and the log output can be watched while debugging.

## 2. File (and Folder) Description

`components\easylogger\port\elog_port.c` porting reference file

`RVMDK` holds the Keil project files

`EWARM` holds the IAR project files

## 3. Other Features

Uncomment parts of `app\src\app.c` to test the following features.

- `elog_set_output_enabled(false);` : dynamically enable or disable log output
- `elog_set_filter_lvl(ELOG_LVL_WARN);` : dynamically set the filter priority
- `elog_set_filter_tag("main");` : dynamically set the filter tag
- `elog_set_filter_kw("Hello");` : dynamically set the filter keyword
- `elog_set_filter_tag_lvl("main", ELOG_LVL_WARN);` : dynamically set the filter keyword level
