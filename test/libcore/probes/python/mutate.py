#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Run a list of mutations against one test binary and report which were seen.

Usage:

    python3 mutate.py <spec.py> [--only <substring>] [--target como_linux_x64]

A spec is a python file that defines

    BINARY   = "libcore/como/util/collections/testCollections"   # under $OUT_PATH/test
    TARGET   = "testCollections"                                  # the make target
    FILTER   = ""                                                 # optional gtest filter
    MUTATIONS = [
        ("name", "libcore/src/.../X.cpp", "old text", "new text"),
        ...
    ]

Every mutation is applied to a snapshot of the file it names, the library and
the test are rebuilt, the test is run, and the file is put back. A mutation
that makes the test fail, crash, or run past the timeout is one the tests
*see*; one that leaves the test green is one they do not. The last thing done
is a run with everything restored, so a green baseline is proven at the end
rather than assumed at the start.

Paths in the spec are relative to the repository root. This script only
touches the files its mutation list names, and always restores them - the
restore happens in a ``finally`` so a failed build or a crashed run cannot
leave a mutation in the tree.
"""
import os
import subprocess
import sys

REPO = "/home/xilong/como/como"
TARGET_TREE = "como_linux_x64"
BUILD_TIMEOUT = 1800
RUN_TIMEOUT = 300


def load_spec(path):
    spec = {}
    with open(path, encoding="utf-8") as fd:
        exec(compile(fd.read(), path, "exec"), spec)
    return spec


def run(cmd, cwd=None, timeout=BUILD_TIMEOUT, env=None):
    try:
        done = subprocess.run(cmd, cwd=cwd, stdout=subprocess.PIPE,
                              stderr=subprocess.STDOUT, timeout=timeout,
                              env=env)
        return done.returncode, done.stdout.decode("utf-8", "replace")
    except subprocess.TimeoutExpired:
        return -9, "timeout"


def build(targets):
    script = ("source build/envsetup.sh >/dev/null 2>&1 && "
              "%s >/dev/null 2>&1 && cd \"$OUT_PATH\" && make -j20 -k %s"
              % (TARGET_TREE, " ".join(targets)))
    return run(["bash", "-c", script], cwd=REPO)


def paths():
    script = ("source build/envsetup.sh >/dev/null 2>&1 && "
              "%s >/dev/null 2>&1 && echo $OUT_PATH && echo $BIN_PATH && echo $LIB_PATH"
              % TARGET_TREE)
    rc, out = run(["bash", "-c", script], cwd=REPO)
    lines = [l for l in out.splitlines() if l.startswith("/")]
    return lines[0], lines[1], (lines[2] if len(lines) > 2 else "")


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        return 2
    spec = load_spec(sys.argv[1])
    only = sys.argv[sys.argv.index("--only") + 1] if "--only" in sys.argv else None
    global TARGET_TREE
    if "--target" in sys.argv:
        TARGET_TREE = sys.argv[sys.argv.index("--target") + 1]

    binary = spec["BINARY"]
    target = spec["TARGET"]
    gfilter = spec.get("FILTER", "")
    mutations = spec["MUTATIONS"]

    out_path, bin_path, lib_path = paths()
    if not out_path or not bin_path:
        print("the build tree could not be found")
        return 2
    run_env = dict(os.environ)
    run_env["LD_LIBRARY_PATH"] = ":".join([bin_path, out_path, out_path + "/system"])
    run_env["ASAN_OPTIONS"] = "detect_leaks=0:detect_odr_violation=0"
    run_env["LIB_PATH"] = lib_path

    backup = {}
    results = []

    def restore_all():
        for path, data in backup.items():
            with open(path, "wb") as fd:
                fd.write(data)

    base_ok = False
    try:
        # One snapshot per file, before anything is changed: two mutations may
        # name the same file, and a later snapshot would hold the earlier one.
        for _, path, _, _ in mutations:
            full = os.path.join(REPO, path)
            if full not in backup:
                with open(full, "rb") as fd:
                    backup[full] = fd.read()

        for name, path, old, new in mutations:
            if only is not None and only not in name:
                continue
            restore_all()
            full = os.path.join(REPO, path)
            with open(full, "r", encoding="utf-8", newline="") as fd:
                text = fd.read()
            # The old and new text are written with plain newlines in the
            # spec; a file kept with CRLF needs them that way round.
            if "\r\n" in text:
                old_in_file = old.replace("\n", "\r\n")
                new_in_file = new.replace("\n", "\r\n")
            else:
                old_in_file, new_in_file = old, new
            if old_in_file not in text:
                results.append((name, "NOT APPLIED", ""))
                continue
            with open(full, "w", encoding="utf-8", newline="") as fd:
                fd.write(text.replace(old_in_file, new_in_file, 1))

            rc, out = build(["libcore", "comort", target])
            if rc != 0:
                results.append((name, "BUILD FAILED", out[-300:].replace("\n", " ")))
                continue

            cmd = [os.path.join(out_path, "test", binary)]
            if gfilter:
                cmd.append("--gtest_filter=" + gfilter)
            rc, out = run(cmd, cwd=out_path, timeout=RUN_TIMEOUT, env=run_env)
            if rc == 0:
                verdict = "green (not seen)"
            elif rc in (-9, 124, 137):
                verdict = "timeout"
            elif rc < 0 or rc > 128:
                verdict = "crash rc=%d" % rc
            else:
                verdict = "red rc=%d" % rc
            results.append((name, verdict, ""))
            print("%-40s %s" % (name, verdict))

        restore_all()
        rc, _ = build(["libcore", "comort", target])
        if rc == 0:
            cmd = [os.path.join(out_path, "test", binary)]
            if gfilter:
                cmd.append("--gtest_filter=" + gfilter)
            rc, _ = run(cmd, cwd=out_path, timeout=RUN_TIMEOUT, env=run_env)
            base_ok = (rc == 0)
    finally:
        restore_all()

    applied = [r for r in results if r[1] != "NOT APPLIED"]
    seen = sum(1 for _, v, _ in applied if v.split()[0] in ("red", "crash", "timeout"))
    print("\n=== mutation results ===")
    for name, verdict, note in results:
        print("%-40s %s %s" % (name, verdict, note))
    print("\nseen %d / %d applied; baseline after restore: %s"
          % (seen, len(applied), "green" if base_ok else "RED"))
    return 0 if base_ok else 1


if __name__ == "__main__":
    sys.exit(main())
