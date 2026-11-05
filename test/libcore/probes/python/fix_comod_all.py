#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Fix every `while (X->HasNext(hasNext), hasNext) {` (and the `if (..., !hasNext)`
sibling) across libcore/src: ask before the loop and at the top of each pass,
so a refusal propagates instead of being read as "no". Bare it->Next(e); in the
rewritten bodies gets FAIL_RETURN too."""
import io
import re
import sys

def blank(line):
    out = []
    i = 0
    n = len(line)
    while i < n:
        c = line[i]
        if c == '"':
            out.append('"')
            i += 1
            while i < n:
                if line[i] == "\\":
                    i += 2
                    continue
                if line[i] == '"':
                    break
                out.append(" ")
                i += 1
            out.append('"')
            i += 1
        elif c == "'":
            out.append("'")
            i += 1
            while i < n:
                if line[i] == "\\":
                    i += 2
                    continue
                if line[i] == "'":
                    break
                out.append(" ")
                i += 1
            out.append("'")
            i += 1
        else:
            out.append(c)
            i += 1
    return "".join(out)


findings = []


def scan():
    import os
    ROOT = "/home/xilong/como/como/libcore/src"
    rows = []
    for base, dirs, files in os.walk(ROOT):
        for name in sorted(files):
            if not name.endswith((".cpp", ".h")):
                continue
            path = os.path.join(base, name)
            raw = io.open(path, encoding="utf-8", errors="replace", newline="").read()
            lines = raw.replace("\r\n", "\n").split("\n")
            in_block = False
            for idx, line in enumerate(lines):
                line = line.rstrip("\r")
                code = line
                if in_block:
                    end = code.find("*/")
                    if end < 0:
                        code = ""
                    else:
                        code = " " * (end + 2) + code[end + 2:]
                        in_block = False
                b = blank(code)
                if "//" in b:
                    code = code[: b.index("//")]
                    b = b[: b.index("//")]
                if "/*" in b:
                    if "*/" not in b.split("/*", 1)[1]:
                        in_block = True
                    b = b[: b.index("/*")]
                    code = code[: code.index("/*")]
                m = re.search(r"(\w+)->HasNext\(hasNext\),\s*(!?)\s*hasNext\)", b)
                if m and b.strip().startswith("while"):
                    rows.append((path, idx + 1, m.group(1), False))
                elif m and b.strip().startswith("if"):
                    findings.append((path, idx + 1, m.group(1)))
    return rows


def fix():
    rows = scan()
    byfile = {}
    for path, no, obj, neg in rows:
        byfile.setdefault(path, []).append((no, obj, neg))
    print("found:", len(rows), "in", len(byfile), "files")
    changed = 0
    for path, items in sorted(byfile.items()):
        raw = io.open(path, encoding="utf-8", errors="replace", newline="").read()
        eol = "\r\n" if "\r\n" in raw else "\n"
        lines = raw.replace("\r\n", "\n").split("\n")
        for no, obj, neg in sorted(items, key=lambda t: -t[0]):
            i = no - 1
            line = lines[i]
            indent = line[: len(line) - len(line.lstrip())]
            head = line.strip()
            if head.startswith("while"):
                # while (X->HasNext(hasNext), hasNext) {  →
                # while (true) {
                #     FAIL_RETURN(X->HasNext(hasNext));
                #     if (!hasNext) {
                #         break;
                #     }
                brace_at = line.rindex("{")
                lines[i] = line[:brace_at].rstrip() + " " + "{" if line[brace_at - 1] != " " else line[:brace_at] + "{"
                lines[i] = indent + "while (true) {"
                ins = [indent + "    FAIL_RETURN(" + obj + "->HasNext(hasNext));",
                       indent + "    if (!hasNext) {",
                       indent + "        break;",
                       indent + "    }"]
            else:
                # if (X->HasNext(hasNext), !hasNext) {  →
                # FAIL_RETURN(X->HasNext(hasNext));
                # if (!hasNext) {
                brace_at = line.rindex("{")
                lines[i] = line[: line.rindex("{")].rstrip().replace(
                    obj + "->HasNext(hasNext), !hasNext", "KEEP").replace(
                    "(", "(", 1)
                # simpler: rebuild
                cond_at = line.index("(")
                lines[i] = indent + "FAIL_RETURN(" + obj + "->HasNext(hasNext));"
                lines.insert(i + 1, indent + "if (!hasNext) {")
                # the original body follows; close it below
                # find the matching close brace of this if and append a new close
                d = 1
                j = i + 2
                while j < len(lines) and d > 0:
                    d += lines[j].count("{") - lines[j].count("}")
                    j += 1
                lines.insert(j, indent + "}")
                changed += 1
                continue
            # bare Next inside the rewritten body → FAIL_RETURN
            d = 1
            j = i + len(ins) + 1
            while j < len(lines) and d > 0:
                d += lines[j].count("{") - lines[j].count("}")
                j += 1
            for k in range(i + len(ins) + 1, j - 1):
                mm = re.match(r"^(\s*)(" + re.escape(obj) + r")->Next\((\w+)\);\s*$", lines[k])
                if mm:
                    lines[k] = mm.group(1) + "FAIL_RETURN(" + obj + "->Next(" + mm.group(3) + "));"
            lines[i + 1 : i + 1] = ins
            changed += 1
        io.open(path, "w", encoding="utf-8", newline="").write(eol.join(lines))
    print("rewritten loops/ifs:", changed)


if __name__ == "__main__":
    fix()
