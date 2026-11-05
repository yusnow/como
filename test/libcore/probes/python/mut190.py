#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""B190 mutations: each half of the fix must turn the guard test red."""
import shutil
import subprocess
import sys

REPO = "/home/xilong/como/como"
SRC = REPO + "/libcore/src/como/util/concurrent/LinkedTransferQueue.cpp"
BAK = "/home/xilong/hd8t/tmp/nullcheck/LinkedTransferQueue.cpp.mutbak"
OUT_PATH = REPO + "/out/target/como.linux.x64.dbg.address-undefined"
BIN_PATH = REPO + "/bin/target/como.linux.x64.dbg.address-undefined"
TEST = OUT_PATH + "/test/libcore/como/util/concurrent/linkedtransferqueue/testLinkedTransferQueue"

MUTS = [
    ("no-stopwaiting-on-queue-take",
     """            // The wait of this thread is over, but its name may still stand
            // in the list of those who wait: a hand that came later would
            // give its thing to a name of a thread that has gone, and the
            // thing would be handed to nobody.
            if (waiting) {
                StopWaiting(mine);
            }
""",
     ""),
    ("queue-asked-before-the-hand",
     """        if (mine.mMet) {
            // Handed straight over by a thread that came and met this one.
            // This has to be asked before the queue is looked at: the thing
            // handed straight over stands in no queue, and a taker that took
            // one thing out of the queue while a hand had already put another
            // one in this waiter's keeping would take the one and lose the
            // other - the hand would have gone with its Transfer answered
            // and the thing handed to nobody (B190).
            head = std::move(mine.mBrought);
            taken = true;
            return NOERROR;
        }
        if (!mElements.empty()) {""",
     """        if (!mElements.empty()) {
            if (mine.mMet) {
                head = std::move(mine.mBrought);
                taken = true;
                return NOERROR;
            }"""),
]

ENV = dict(__import__("os").environ)
ENV["LIB_PATH"] = BIN_PATH
ENV["LD_LIBRARY_PATH"] = BIN_PATH + ":" + BIN_PATH + "/system"
ENV["ASAN_OPTIONS"] = "detect_leaks=0:detect_odr_violation=0"


def build():
    cmd = ("source %s/build/envsetup.sh >/dev/null 2>&1; "
           "como_linux_x64_aubsan >/dev/null 2>&1; "
           "cd %s && make -j16 libcore && cp libcore/src/libcore.so %s/libcore.so"
           % (REPO, OUT_PATH, BIN_PATH))
    for _ in range(4):
        p = subprocess.run(["bash", "-c", cmd], stdout=subprocess.PIPE,
                           stderr=subprocess.STDOUT)
        if p.returncode == 0:
            return True
    sys.stderr.write(p.stdout.decode("utf-8", "replace")[-1000:])
    return False


def run():
    p = subprocess.run([TEST, "--gtest_filter=*AThingHandedStraightOverIsNotLost*"],
                       stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                       env=ENV, timeout=120)
    text = p.stdout.decode("utf-8", "replace")
    if "[  PASSED  ]" in text and "FAILED" not in text:
        return "GREEN"
    return "rc=%d" % p.returncode


def main():
    shutil.copyfile(SRC, BAK)
    try:
        for name, old, new in MUTS:
            with open(SRC) as f:
                text = f.read()
            if old not in text:
                print("%-36s NOT APPLIED" % name)
                continue
            with open(SRC, "w") as f:
                f.write(text.replace(old, new, 1))
            try:
                verdict = "BUILD FAILED" if not build() else run()
            finally:
                shutil.copyfile(BAK, SRC)
                build()
            print("%-36s %s" % (name, verdict))
            sys.stdout.flush()
    finally:
        shutil.copyfile(BAK, SRC)
        build()
        print("BASELINE %s" % run())


if __name__ == "__main__":
    main()
