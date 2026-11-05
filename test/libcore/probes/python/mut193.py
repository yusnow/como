#!/usr/bin/env python3
"""B193 mutations: each propagation layer removed must turn the guard test red."""
import shutil
import subprocess
import sys

REPO = "/home/xilong/como/como"
OUT_PATH = REPO + "/out/target/como.linux.x64.rls"
BIN_PATH = REPO + "/bin/target/como.linux.x64.rls"
TEST = OUT_PATH + "/test/libcore/como/util/vector/testVector"

FILES = [
    REPO + "/libcore/src/como/core/CStringBuilder.cpp",
    REPO + "/libcore/src/como/util/AbstractCollection.cpp",
    REPO + "/libcore/src/como/util/AbstractMap.cpp",
]

MUTS = [
    ("sb-append-no-propagate", 0,
     """    AutoPtr<IObject> asObject = IObject::Probe(obj);
    if (nullptr == asObject.Get()) {
        return Append(Object::ToString(obj));
    }
    String info;
    FAIL_RETURN(asObject->ToString(info));
    return Append(info);""",
     """    return Append(Object::ToString(obj));"""),
    ("collection-tostring-no-propagate", 1,
     """        if (IInterface::Equals(e, (ICollection*)this)) {
            sb->Append(String("(this Collection)"));
        }
        else {
            // The text of the element is what the element's own ToString
            // says, and what it refuses is refused here: the refusal of a
            // collection standing inside another is not swallowed into a
            // text of nothing (B193).
            FAIL_RETURN(sb->Append(e));
        }""",
     """        sb->Append(IInterface::Equals(e, (ICollection*)this) ? String("(this Collection)")
                                                             : Object::ToString(e));"""),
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
    only = sys.argv[1] if len(sys.argv) > 1 else None
    backs = {}
    try:
        for name, idx, old, new in MUTS:
            if only and only not in name:
                continue
            path = FILES[idx]
            if path not in backs:
                backs[path] = open(path, encoding="utf-8", newline="").read()
            text = backs[path]
            if old not in text:
                print("%-36s NOT APPLIED" % name)
                continue
            with open(path, "w", encoding="utf-8", newline="") as f:
                f.write(text.replace(old, new, 1))
            try:
                verdict = "BUILD FAILED" if not build() else run()
            finally:
                with open(path, "w", encoding="utf-8", newline="") as f:
                    f.write(backs[path])
                build()
            print("%-36s %s" % (name, verdict))
            sys.stdout.flush()
    finally:
        build()
        print("BASELINE %s" % run())


if __name__ == "__main__":
    main()
