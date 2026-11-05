#!/usr/bin/env python3
"""B192 mutations: each guard removed must turn the guard tests red."""
import shutil
import subprocess
import sys

REPO = "/home/xilong/como/como"
SRC = REPO + "/libcore/src/como/core/StringFactory.cpp"
BAK = "/home/xilong/hd8t/tmp/nullcheck/StringFactory.cpp.mutbak"
OUT_PATH = REPO + "/out/target/como.linux.x64.rls"
BIN_PATH = REPO + "/bin/target/como.linux.x64.rls"
TEST = OUT_PATH + "/test/libcore/como/io/charset/coder/testCharsetCoder"

MUTS = [
    ("decode-error-read-past",
     """        // The charset answers the text it read, or an error: an error read
        // past is how a failure comes to look like a text that is not there,
        // and the buffer that is then asked for its length is a null one
        // (B192).
        FAIL_RETURN(cs->Decode(bb, cb));""",
     """        cs->Decode(bb, cb);"""),
    ("no-buffer-read-through",
     """        // Nor does an answer of success stand for a buffer that is not
        // there: a charset that says it worked without saying where the
        // text stands has broken its contract, and that is refused rather
        // than read through.
        if (nullptr == cb) {
            return como::core::E_NULL_POINTER_EXCEPTION;
        }""",
     ""),
]

ENV = dict(__import__("os").environ)
ENV["LIB_PATH"] = BIN_PATH
ENV["LD_LIBRARY_PATH"] = ":".join([
    BIN_PATH, BIN_PATH + "/system", OUT_PATH, OUT_PATH + "/system",
    OUT_PATH + "/como/runtime", OUT_PATH + "/libcore/src"])
ENV["ASAN_OPTIONS"] = "detect_odr_violation=0:detect_leaks=0"


def build():
    cmd = ("source %s/build/envsetup.sh >/dev/null 2>&1; "
           "como_linux_x64 >/dev/null 2>&1; "
           "cd %s && make -j16 libcore && cp libcore/src/libcore.so %s/libcore.so"
           % (REPO, OUT_PATH, BIN_PATH))
    for _ in range(4):
        p = subprocess.run(["bash", "-c", cmd], stdout=subprocess.PIPE,
                           stderr=subprocess.STDOUT)
        if p.returncode == 0:
            return True
    return False


def run():
    p = subprocess.run([TEST], stdout=subprocess.PIPE,
                       stderr=subprocess.STDOUT, env=ENV, timeout=120)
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
                print("%-32s NOT APPLIED" % name)
                continue
            with open(SRC, "w") as f:
                f.write(text.replace(old, new, 1))
            try:
                verdict = "BUILD FAILED" if not build() else run()
            finally:
                shutil.copyfile(BAK, SRC)
                build()
            print("%-32s %s" % (name, verdict))
            sys.stdout.flush()
    finally:
        shutil.copyfile(BAK, SRC)
        build()
        print("BASELINE %s" % run())


if __name__ == "__main__":
    main()
