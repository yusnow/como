#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""B189 mutations: remove each null guard, expect the guard test to turn red."""
import os
import shutil
import subprocess
import sys

REPO = "/home/xilong/como/como"
OUT_PATH = REPO + "/out/target/como.linux.x64.rls"
BIN_PATH = REPO + "/bin/target/como.linux.x64.rls"
TEST = OUT_PATH + "/test/bug_hunting/nullprobe/testBugHuntNullProbe"

FILES = [
    "/home/xilong/como/como/libcore/src/como/math/BigDecimal.cpp",
    "/home/xilong/como/como/libcore/src/como/io/File.cpp",
    "/home/xilong/como/como/libcore/src/como/util/TreeSet.cpp",
    "/home/xilong/como/como/libcore/src/como/core/StringFactory.cpp",
    "/home/xilong/como/como/libcore/src/libcore/util/ZoneInfo.cpp",
    "/home/xilong/como/como/libcore/src/como/util/Collections.cpp",
]

# (name, file, old, new, gtest filter)
MUTS = [
    ("bd-add-no-guard",
     FILES[0],
     "    // java/math/BigDecimal.java:519 reads augend first thing, so a null is a\n"
     "    // NullPointerException and not a crash.\n"
     "    if (nullptr == augend) {\n"
     "        return como::core::E_NULL_POINTER_EXCEPTION;\n"
     "    }\n",
     "",
     "PublicEntryNullArgument.BigDecimalAddNull"),
    ("bd-add3-no-guard",
     FILES[0],
     "    // java/math/BigDecimal.java:555 reads augend and mc first thing, so a null\n"
     "    // is a NullPointerException and not a crash.\n"
     "    if (nullptr == augend || nullptr == mc) {\n"
     "        return como::core::E_NULL_POINTER_EXCEPTION;\n"
     "    }\n",
     "",
     "PublicEntryNullArgument.BigDecimalAddNullWithContext:PublicEntryNullArgument.BigDecimalAddContextOfNothing"),
    ("bd-addmult10-no-guard",
     FILES[0],
     "    // java/math/BigDecimal.java:566 reads both operands first thing, so a null\n"
     "    // is a NullPointerException and not a crash.\n"
     "    if (nullptr == thisValue || nullptr == augend) {\n"
     "        return como::core::E_NULL_POINTER_EXCEPTION;\n"
     "    }\n",
     "",
     "PublicEntryNullArgument.BigDecimalAddNull"),  # reachable only through the guarded Add; kept to show it is defense
    ("file-ctor-no-guard",
     FILES[1],
     "    // java/io/File.java:432 reads the uri first thing, so a null is a\n"
     "    // NullPointerException and not a crash.\n"
     "    if (nullptr == uri) {\n"
     "        return como::core::E_NULL_POINTER_EXCEPTION;\n"
     "    }\n",
     "",
     "PublicEntryNullArgument.AFileOfANullUriIsRefused"),
    ("treeset-ctor-no-guard",
     FILES[2],
     "    // java/util/TreeSet.java:229 reads s first thing, so a null is a\n"
     "    // NullPointerException and not a crash. A null collection still comes\n"
     "    // round to AddAll, which refuses it the same way.\n"
     "    if (nullptr == s) {\n"
     "        return como::core::E_NULL_POINTER_EXCEPTION;\n"
     "    }\n",
     "",
     "PublicEntryNullArgument.ATreeSetOfANullSortedSetIsRefused"),
    ("stringfactory-no-guard",
     FILES[3],
     "    // java/lang/String.java:424 reads the charset first thing, so a null is a\n"
     "    // NullPointerException and not a crash.\n"
     "    if (nullptr == cs) {\n"
     "        return como::core::E_NULL_POINTER_EXCEPTION;\n"
     "    }\n",
     "",
     "PublicEntryNullArgument.BigDecimalAddNull"),  # no public caller today; guard is contract only
    ("zoneinfo-no-guard",
     FILES[4],
     "    // java/util/TimeZone.java:1218 reads time first thing, so a null is a\n"
     "    // NullPointerException and not a crash - SimpleTimeZone, the other one of\n"
     "    // the pair, refuses it the same way.\n"
     "    if (nullptr == time) {\n"
     "        return como::core::E_NULL_POINTER_EXCEPTION;\n"
     "    }\n",
     "",
     "PublicEntryNullArgument.AZoneInfoNeedsADateToo"),
    ("reversecmp2-no-guard",
     FILES[5],
     "    // java/lang/Object.java:162: equals(null) is false, not a crash.\n"
     "    if (nullptr == obj) {\n"
     "        isEqual = false;\n"
     "        return NOERROR;\n"
     "    }\n",
     "",
     "PublicEntryNullArgument.AReverseComparatorEqualsNothing"),
]

ENV = dict(os.environ)
ENV["LIB_PATH"] = BIN_PATH
ENV["LD_LIBRARY_PATH"] = ":".join([
    BIN_PATH, BIN_PATH + "/system", OUT_PATH, OUT_PATH + "/system",
    OUT_PATH + "/como/runtime", OUT_PATH + "/libcore/src"])
ENV["ASAN_OPTIONS"] = "detect_odr_violation=0:detect_leaks=0"


def build():
    cmd = ("source %s/build/envsetup.sh >/dev/null 2>&1; "
           "como_linux_x64 >/dev/null 2>&1; "
           "cd %s && make -j16 libcore testBugHuntNullProbe && "
           "cp libcore/src/libcore.so %s/libcore.so" % (REPO, OUT_PATH, BIN_PATH))
    for _ in range(4):
        p = subprocess.run(["bash", "-c", cmd], stdout=subprocess.PIPE,
                           stderr=subprocess.STDOUT)
        if p.returncode == 0:
            return True
    sys.stderr.write(p.stdout.decode("utf-8", "replace")[-1200:])
    return False


def run(filt):
    p = subprocess.run([TEST, "--gtest_filter=" + filt], stdout=subprocess.PIPE,
                       stderr=subprocess.STDOUT, env=ENV, timeout=120)
    text = p.stdout.decode("utf-8", "replace")
    if "[  PASSED  ]" in text and "FAILED" not in text:
        return "GREEN"
    return "rc=%d" % p.returncode


def main():
    only = sys.argv[1] if len(sys.argv) > 1 else None
    backs = {}
    try:
        for name, path, old, new, filt in MUTS:
            if only and only not in name:
                continue
            if path not in backs:
                backs[path] = open(path, encoding="utf-8").read()
            text = backs[path]
            if old not in text:
                print("%-32s NOT APPLIED" % name)
                continue
            with open(path, "w", encoding="utf-8") as f:
                f.write(text.replace(old, new, 1))
            try:
                verdict = "BUILD FAILED" if not build() else run(filt)
            finally:
                with open(path, "w", encoding="utf-8") as f:
                    f.write(backs[path])
                build()
            print("%-32s %s" % (name, verdict))
            sys.stdout.flush()
    finally:
        build()
        print("BASELINE %s" % run("PublicEntryNullArgument*"))


if __name__ == "__main__":
    main()
