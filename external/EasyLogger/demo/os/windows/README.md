# windows demo

---

## 1. Introduction

Build with GCC. Log output is tested through the `test_elog()` function in `main.c`.

The file plugin is already enabled, so logs can be stored to a file automatically.

### 1.1 How to Use

Configure the build environment before use. After configuration succeeds, run the `make.bat` script. When the build finishes, open `out\EasyLoggerWinDemo.exe` to see the result.

## 2. File (and Folder) Description

`easylogger\port\elog_port.c` porting reference file

## 3. Other Features

Uncomment parts of `main.c` to test the following features.

- `elog_set_output_enabled(false);` : dynamically enable or disable log output
- `elog_set_filter_lvl(ELOG_LVL_WARN);` : dynamically set the filter priority
- `elog_set_filter_tag("main");` : dynamically set the filter tag
- `elog_set_filter_kw("Hello");` : dynamically set the filter keyword
- `elog_set_filter_tag_lvl("main", ELOG_LVL_WARN);` : dynamically set the filter keyword level
