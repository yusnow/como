#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""MISRA one-statement-per-line scanner, v2 (per-line independent)."""
import io
import os
import re

ROOT = "/home/xilong/como/como/libcore"
EXTS = (".cpp", ".cc", ".cxx", ".hpp", ".hh", ".hxx", ".h")

CTRL = re.compile(r"^(\s*)((?:else\s+if|if|while|for|switch)\s*\(|else\b)")
TYPEKW = re.compile(r"^\s*(struct|class|enum|union|namespace)\b")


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


def scan_file(path, findings):
    raw = io.open(path, encoding="utf-8", errors="replace", newline="").read()
    text = raw.replace("\r\n", "\n")
    lines = text.split("\n")
    in_block = False
    pending_open = False  # previous line ends with an unclosed paren
    for idx, line in enumerate(lines):
        line = line.rstrip("\r")
        no = idx + 1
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
        stripped = b.strip()
        opens = b.count("(") - b.count(")")
        cbraces = b.count("{") - b.count("}")
        line_open = pending_open or opens > 0
        pending_open = opens > 0
        if not stripped or pending_open or (stripped[0] in "})" and cbraces <= 0 and opens <= 0):
            continue
        if stripped.startswith("#define"):
            d = 0
            semis = 0
            for ch in stripped:
                if ch == "(":
                    d += 1
                elif ch == ")":
                    d -= 1
                elif ch == ";" and d == 0:
                    semis += 1
            if semis >= 2:
                findings.append((path, no, "MACRO", line.rstrip()))
            continue
        if line_open:
            continue
        # per-line balanced constructs
        kind = None
        ctrl = CTRL.match(b)
        if ctrl:
            # find the closing paren of the control header, then what follows
            d = 0
            close = -1
            for i in range(ctrl.end() - 1, len(b)):
                if b[i] == "(":
                    d += 1
                elif b[i] == ")":
                    d -= 1
                    if d == 0:
                        close = i
                        break
            after = b[close + 1:].strip() if close >= 0 else ""
            after = after.rstrip("\\").rstrip()
            if after and after != "{":
                kind = "M1"
        elif re.match(r"^\s*do\s*\{", b) and re.search(r"\}\s*while\s*\(", b):
            kind = "M4"
        elif re.match(r"^\s*try\s*\{", b) and re.search(r"\}\s*catch", b):
            kind = "M5"
        elif cbraces == 0 and b.count("{") >= 1 and stripped.endswith(("}", "};")):
            brace_at = b.index("{")
            before = b[:brace_at].strip()
            inner = b[brace_at + 1 : b.rindex("}")]
            if ";" in inner:
                if re.search(r"\)\s*(const\s*)?(noexcept\s*)?$", before) and not before.startswith("="):
                    kind = "M7"
                elif TYPEKW.match(before) or before.startswith(("=", "(", ",", "{")):
                    kind = None
                else:
                    kind = "M3"
        elif cbraces == 0 and b.count("{") == 0:
            d = 0
            cuts = []
            for i, ch in enumerate(b):
                if ch == "(":
                    d += 1
                elif ch == ")":
                    d -= 1
                elif ch == ";" and d == 0:
                    cuts.append(i)
            if len(cuts) >= 2:
                segs = []
                prev = 0
                for cpos in cuts:
                    seg = b[prev:cpos].strip()
                    prev = cpos + 1
                    if seg:
                        segs.append(seg)
                tail = b[prev:].strip()
                if tail:
                    segs.append(tail)
                if len(segs) >= 2 and not TYPEKW.match(b):
                    kind = "M2"
        if kind:
            findings.append((path, no, kind, line.rstrip()))


def main():
    findings = []
    count = 0
    for base, dirs, files in os.walk(ROOT):
        for name in sorted(files):
            if name.endswith(EXTS):
                count += 1
                scan_file(os.path.join(base, name), findings)
    with io.open("/tmp/misra_inventory.txt", "w", encoding="utf-8") as f:
        for path, no, kind, line in findings:
            f.write("%s\t%d\t%s\t%s\n" % (path, no, kind, line))
    by = {}
    for _, _, kind, _ in findings:
        by[kind] = by.get(kind, 0) + 1
    print("files scanned:", count)
    print("findings:", len(findings))
    for k in sorted(by):
        print("  %s: %d" % (k, by[k]))
    print("inventory: /tmp/misra_inventory.txt")


if __name__ == "__main__":
    main()
