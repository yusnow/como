"""Check that a .cdl file differs from its committed version only by comments.

usage:
    python3 tools/cdl_comment_check.py <file.cdl> [<file.cdl> ...]

Every file is compared with the `HEAD` version of the same path. The doc
comments and the ordinary comments are removed from both sides, the code and
the `//@IType_N#` / `// @hide` lines are kept, and the two results are
compared line by line (blank lines and trailing blanks are ignored, so a
missing newline at the end of the file is not reported).

A file prints `OK` when nothing but comments changed and every contract
marker of the working version is still in place; it prints `CHANGED` and the
diff of the stripped versions otherwise, which is the case to look at: a
comment block can only add text, it can never move or drop a line of code.
"""

import argparse
import difflib
import os
import subprocess
import sys


def strip(text):
    """Return the text without the comments, one entry per remaining line.

    A `//@IType_N#` contract marker and a `// @hide` attribute line are kept,
    they are part of the contract and not prose; an ordinary comment is
    dropped with the rest of its line.
    """
    out, i, n = [], 0, len(text)
    while i < n:
        if text.startswith("//@", i) or text.startswith("// @", i):
            j = text.find("\n", i)
            j = n if j < 0 else j
            out.append(text[i:j])
            i = j
        elif text.startswith("//", i):
            j = text.find("\n", i)
            i = n if j < 0 else j
        elif text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            out.append("\n" * text.count("\n", i, j))
            i = j
        else:
            out.append(text[i])
            i += 1
    lines = [line.rstrip() for line in "".join(out).split("\n")]
    return [line for line in lines if line != ""]


def committed(root, path):
    """Return the HEAD version of `path`, the empty string when it is new."""
    result = subprocess.run(["git", "show", "HEAD:" + path], cwd=root,
                            stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
    return result.stdout.decode("utf-8") if result.returncode == 0 else ""


def main(argv):
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--root", default=".", help="the repository root")
    parser.add_argument("files", nargs="+", help="the .cdl files to check")
    args = parser.parse_args(argv)
    root = os.path.abspath(args.root)

    changed = 0
    for path in args.files:
        with open(os.path.join(root, path), encoding="utf-8") as handle:
            new = handle.read()
        old = strip(committed(root, path))
        code = strip(new)
        markers = sum(1 for line in code if line.strip().startswith("//@"))
        if old == code:
            print("OK      %s (%d markers kept)" % (path, markers))
            continue
        changed += 1
        print("CHANGED %s" % path)
        for line in difflib.unified_diff(old, code, "HEAD", "work",
                                         lineterm="", n=1):
            print("   " + line)
    print("files with code changes: %d" % changed)
    return 1 if changed else 0


if __name__ == "__main__":
    try:
        sys.exit(main(sys.argv[1:]))
    except BrokenPipeError:          # the caller closed the pipe, `| head`
        sys.exit(0)
