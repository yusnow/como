#!/usr/bin/env python3
#=========================================================================
# Copyright (C) 2026 The C++ Component Model(COMO) Open Source Project
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#      http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
#=========================================================================
"""Counts what the Android test trees hold and what COMO answers to it.

The three hand-written documents under docs/libcore say why each test was or
was not migrated.  This script answers the other half of the question, which
has to be recomputed every round and therefore must not be written by hand:
how many test methods the two Android trees hold, which of them have a COMO
test class of the same name, and how many cases that class runs.

Two names are taken to be the same class when they agree after dropping a
leading C (the coclass prefix COMO uses: CConcurrentHashMapTest) and a
trailing Test.

Usage (from the repository root):

    python3 tools/libcore_migration_status.py                  # write the doc
    python3 tools/libcore_migration_status.py --print          # only print
    python3 tools/libcore_migration_status.py --log <suite.log>

--log takes the output of tools/runAllTests.sh.  With it, only the COMO
directories whose binary actually ran are counted, so that the two sides of
the page talk about the same thing.
"""

import argparse
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

HARMONY = "/home/xilong/Android80/libcore/harmony-tests/src/test/java/org/apache/harmony/tests"
JSR166 = "/home/xilong/Android80/libcore/jsr166-tests/src/test/java/jsr166"
COMO_TESTS = os.path.join(ROOT, "test", "libcore")
OUT_DOC = os.path.join(ROOT, "docs", "libcore", "migration_status.md")

METHOD = re.compile(r"public\s+void\s+(test[A-Za-z0-9_]*)")
SUITE = re.compile(r"^TEST\s*\(\s*([A-Za-z0-9_]+)\s*,", re.M)
TARGET = re.compile(r"add_executable\(\s*([A-Za-z0-9_]+)", re.M)
RAN = re.compile(r"\[(?:PASSED|FAILED|TIMEOUT|SKIPPED)\s*\]\s*(\S+)")

# The classes the two migration documents record as migrated into a directory
# whose name is not the class name.  Kept by hand on purpose: a guess made from
# the directory name would claim a class is covered when only its neighbour is.
ALIASES = {
    "ThreadPoolExecutorTest": "como/util/concurrent/executor",
    "ExecutorsTest": "como/util/concurrent/executor",
    "ThreadPoolExecutorSubclassTest": "como/util/concurrent/executor",
    "AbstractQueueTest": "como/util/abstractqueue",
    "ConcurrentHashMap8Test": "como/util/concurrent/concurrenthashmap",
    "ConcurrentSkipListMapTest": "como/util/concurrent/skiplist",
    "ConcurrentSkipListSetTest": "como/util/concurrent/skiplist",
    "ConcurrentSkipListSubMapTest": "como/util/concurrent/skiplist",
    "ConcurrentSkipListSubSetTest": "como/util/concurrent/skiplist",
    "CopyOnWriteArrayListTest": "como/util/concurrent/copyonwrite",
    "CopyOnWriteArraySetTest": "como/util/concurrent/copyonwrite",
    "AtomicIntegerArrayTest": "como/util/concurrent/atomic/integerarray",
    "AtomicLongArrayTest": "como/util/concurrent/atomic/longarray",
    "AtomicReferenceArrayTest": "como/util/concurrent/atomic/referencearray",
    "AtomicStampedReferenceTest": "como/util/concurrent/atomic/stampedreference",
    "AtomicMarkableReferenceTest": "como/util/concurrent/atomic/markablereference",
    "DoubleAdderTest": "como/util/concurrent/atomic/doubleadder",
    "LongAdderTest": "como/util/concurrent/atomic/longadder",
    "AtomicReferenceTest": "como/util/concurrent/atomic/atomicreference",
    "ThreadLocalTest": "como/core/threadlocal",
}


def methods_in(path):
    with open(path, "r", errors="replace") as f:
        return METHOD.findall(f.read())


def android_tree(top, suffix, kind):
    """One entry per test class: the class name, its file and its methods."""
    found = []
    for walk, _, files in os.walk(top):
        for name in sorted(files):
            if not name.endswith(suffix):
                continue
            path = os.path.join(walk, name)
            found.append({
                "kind": kind,
                "class": name[:-len(suffix)],
                "file": os.path.relpath(path, top),
                "is_test": name.endswith("Test" + suffix),
                "methods": methods_in(path),
            })
    return found


def key_of(name):
    if name.startswith("C") and len(name) > 1 and name[1].isupper():
        name = name[1:]
    if name.endswith("Test"):
        name = name[:-len("Test")]
    return name


def como_classes():
    """key -> (directories, cases, build target) over the whole tree."""
    classes = {}
    per_dir = {}
    for walk, _, files in os.walk(COMO_TESTS):
        if "main.cpp" not in files:
            continue
        with open(os.path.join(walk, "main.cpp"), "r", errors="replace") as f:
            names = SUITE.findall(f.read())
        target = ""
        lists = os.path.join(walk, "CMakeLists.txt")
        if os.path.exists(lists):
            with open(lists, "r", errors="replace") as f:
                found = TARGET.findall(f.read())
            if found:
                target = found[0]
        here = os.path.relpath(walk, COMO_TESTS)
        per_dir[here] = (len(names), target)
        for suite in set(names):
            key = key_of(suite)
            count = names.count(suite)
            if key in classes:
                old = classes[key]
                dirs = old[0]
                if here not in dirs:
                    dirs = dirs + [here]
                classes[key] = (dirs, old[1] + count, target)
            else:
                classes[key] = ([here], count, target)
    return classes, per_dir


def suite_summary(log):
    """The numbers the runner printed at the end, when there is a log."""
    if not log or not os.path.exists(log):
        return None
    with open(log, "r", errors="replace") as f:
        text = f.read()
    totals = {}
    for name, key in (("Test binaries", "binaries"), ("Passed", "passed"),
                      ("Failed", "failed"), ("Skipped", "skipped")):
        m = re.search(r"%s\s*:\s*(\d+)" % name, text)
        totals[key] = int(m.group(1)) if m else 0
    m = re.search(r"Total cases\s*:\s*(\d+)", text)
    totals["cases"] = int(m.group(1)) if m else 0
    totals["ran"] = set(os.path.basename(p) for p in RAN.findall(text))
    return totals


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--print", dest="to_print", action="store_true")
    parser.add_argument("--log", default="")
    args = parser.parse_args()

    harmony = android_tree(HARMONY, ".java", "harmony")
    jsr = android_tree(JSR166, ".java", "jsr166")
    classes, per_dir = como_classes()
    totals = suite_summary(args.log)

    if totals and totals["ran"]:
        classes = dict((k, v) for (k, v) in classes.items() if v[2] in totals["ran"])

    rows = []
    for item in harmony + jsr:
        if not item["is_test"]:
            continue
        hit = classes.get(key_of(item["class"]))
        where = hit[0] if hit else []
        cases = hit[1] if hit else 0
        alias = ALIASES.get(item["class"])
        if not hit and alias and (not totals or
                per_dir.get(alias, (0, ""))[1] in totals["ran"]):
            where = [alias]
            cases = per_dir[alias][0]
        rows.append((item["kind"], item["class"], len(item["methods"]),
                     where, cases))
    rows.sort(key=lambda r: (-r[2], r[0], r[1]))
    matched = sum(1 for r in rows if r[3])
    cases = sum(v[1] for v in classes.values())
    dirs = set()
    for (where, _, _) in classes.values():
        dirs.update(where)

    out = []
    add = out.append
    add("# libcore 迁移进度（由脚本生成）\n")
    add("这一页是**数出来的**，不是写下来的：`python3 tools/libcore_migration_status.py --log <全套日志>`\n"
        "重跑一遍就更新。为什么某个方法没迁、某个缺陷为什么这么改，写在\n"
        "`android_tests_migration.md`（harmony）、`jsr166_tests_migration.md`（并发）与\n"
        "`libcore_gap.md`（实现缺口）里；这一页只回答「有多少、对得上几个」。\n")

    add("\n## 1. 两个 Android 测试树的规模\n")
    add("\n| 树 | `.java` 文件 | `*Test.java` 测试类 | 测试方法声明 | 不同的方法名 |\n"
        "|---|---:|---:|---:|---:|")
    for name, tree in (("harmony-tests", harmony), ("jsr166-tests", jsr)):
        tests = [c for c in tree if c["is_test"]]
        declared = sum(len(c["methods"]) for c in tests)
        distinct = len(set(m for c in tests for m in c["methods"]))
        add("| %s | %d | %d | %d | %d |"
            % (name, len(tree), len(tests), declared, distinct))
    add("\n\n按 `public void test*` 数，一个声明算一个；同一棵树里重名的重载各自算一个，"
        "所以「声明」与「不同的方法名」是两个数（jsr166 差得最多：它用同名重载覆盖不同的构造）。\n")

    add("\n## 2. COMO 这一侧\n")
    add("\n| 项 | 数 |\n|---|---:|")
    add("| 测试目录 | %d |" % len(dirs))
    add("| 测试类（`TEST(类名, …)` 的类名，去掉 `C` 与 `Test` 之后） | %d |" % len(classes))
    add("| 用例（`TEST(…)` 计数） | %d |" % cases)
    add("| 与 Android 测试类对得上号的 | %d |" % matched)
    if totals:
        add("\n最近一次全套：**%d 二进制 / %d passed / %d failed / %d skipped / %d 例**。"
            % (totals["binaries"], totals["passed"], totals["failed"],
               totals["skipped"], totals["cases"]))
        add("\n第二张表的「用例」只数 `TEST(…)`，全套的例数还包括 `TEST_P` 展开与"
            "非 libcore 目录（`test/runtime`、`test/bug_hunting`），两个数不该相等。\n")

    add("\n## 3. 按测试方法对齐（有同名测试类的）\n")
    add("\n「Android 方法」是那个类里 `public void test*` 的个数，"
        "「COMO 用例」是这一类所有目录里 `TEST(…)` 的个数 —— **两个数不该相等**，也不该拿来相减："
        "一个 COMO 用例通常盖住 Android 的两三条（它们是同一个边界的重复写法），"
        "而 Android 里大量方法这一边根本没有对应 API（原因写在 §7 与那两份迁移文档里）。"
        "这一栏只说明「这一类有本地判据」，不说明覆盖了几成。\n")
    add("\n| 来源 | Android 测试类 | Android 方法 | COMO 目录 | COMO 用例 |\n"
        "|---|---|---:|---|---:|")
    for kind, klass, count, where, n in rows:
        if where:
            add("| %s | %s | %d | %s | %d |"
                % (kind, klass, count, ", ".join("`test/libcore/%s`" % w for w in where), n))

    add("\n## 4. 没有同名测试类的（要人去看是不是真的不适用）\n")
    add("\n这一栏每次重跑都会变短：迁过的类落进上一张表，剩下的必须逐个说明原因，"
        "写在上面那三份文档里。按 Android 的方法数从多到少排。\n")
    for kind, klass, count, where, n in rows:
        if not where:
            add("\n- %s `%s`（%d 个方法）" % (kind, klass, count))

    text = "\n".join(out) + "\n"
    if args.to_print:
        sys.stdout.write(text)
        return 0
    with open(OUT_DOC, "w") as f:
        f.write(text)
    sys.stdout.write("wrote %s\n" % OUT_DOC)
    return 0


if __name__ == "__main__":
    sys.exit(main())
