#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""MISRA one-statement-per-line fixer.

Reads /tmp/misra_inventory.txt, splits each finding into one statement per
line, preserving semantics, indentation and the file's line endings.
Linux.cpp macro continuation lines (trailing backslash) are left alone and
reported as manual.
"""
import io
import re

INV = "/tmp/misra_inventory.txt"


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


def split_statements(code):
    """Split a balanced line into top-level statements (positions in code)."""
    d = 0
    cuts = []
    for i, ch in enumerate(code):
        if ch == "(":
            d += 1
        elif ch == ")":
            d -= 1
        elif ch == ";" and d == 0:
            cuts.append(i)
    return cuts


def match_brace(code, open_at):
    d = 0
    for i in range(open_at, len(code)):
        if code[i] == "{":
            d += 1
        elif code[i] == "}":
            d -= 1
            if d == 0:
                return i
    return -1


def fix_line(line, kind):
    """Return the replacement lines (without endings) or None."""
    b = blank(line)
    indent = line[: len(line) - len(line.lstrip())]
    body_indent = indent + "    "

    if kind == "M1" or kind == "M3":
        open_at = b.index("{")
        close_at = match_brace(b, open_at)
        if close_at < 0:
            return None
        head = line[:open_at + 1]
        tail = line[close_at + 1:].strip()
        inner = line[open_at + 1 : close_at]
        cuts = split_statements(b[open_at + 1 : close_at])
        if not cuts:
            return None
        stmts = []
        prev = 0
        for cpos in cuts:
            seg = inner[prev:cpos].strip()
            prev = cpos + 1
            if seg:
                stmts.append(seg)
        tailseg = inner[prev:].strip()
        if tailseg:
            stmts.append(tailseg)
        if not stmts:
            return None
        out = [head]
        for s in stmts:
            out.append(body_indent + s + ";")
        out.append(indent + "}" + ((" " + tail) if tail else ""))
        return out

    if kind == "M7":
        open_at = b.index("{")
        close_at = match_brace(b, open_at)
        if close_at < 0:
            return None
        head = line[:open_at].rstrip()
        tail = line[close_at + 1:].strip()
        inner = line[open_at + 1 : close_at]
        cuts = split_statements(b[open_at + 1 : close_at])
        stmts = []
        prev = 0
        for cpos in cuts:
            seg = inner[prev:cpos].strip()
            prev = cpos + 1
            if seg:
                stmts.append(seg)
        tailseg = inner[prev:].strip()
        if tailseg:
            stmts.append(tailseg)
        if not stmts:
            return None
        out = [head, indent + "{"]
        for s in stmts:
            out.append(body_indent + s + ";")
        out.append(indent + "}" + ((" " + tail) if tail else ""))
        return out

    return None


def main():
    rows = []
    with io.open(INV, encoding="utf-8") as f:
        for line in f:
            parts = line.rstrip("\n").split("\t")
            if len(parts) >= 4:
                rows.append((parts[0], int(parts[1]), parts[2], parts[3]))
    byfile = {}
    for path, no, kind, text in rows:
        if kind in ("M1", "M3", "M7"):
            byfile.setdefault(path, []).append((no, kind, text))

    fixed = 0
    manual = []
    fixed_rows = []
    for path, items in sorted(byfile.items()):
        raw = io.open(path, encoding="utf-8", errors="replace", newline="").read()
        eol = "\r\n" if "\r\n" in raw else "\n"
        lines = raw.replace("\r\n", "\n").split("\n")
        for no, kind, text in sorted(items, key=lambda t: -t[0]):
            line = lines[no - 1].rstrip("\r")
            if line.rstrip().endswith("\\"):
                manual.append((path, no, "macro-continuation",
                               "multi-line macro body: left untouched"))
                continue
            newlines = fix_line(line, kind)
            if newlines is None:
                manual.append((path, no, kind, "could not split safely"))
                continue
            lines[no - 1 : no] = newlines
            fixed += 1
            fixed_rows.append((path, no, text.strip()[:90]))
        io.open(path, "w", encoding="utf-8", newline="").write(eol.join(lines))

    with io.open("/tmp/misra_fixed.txt", "w", encoding="utf-8") as f:
        for path, no, text in fixed_rows:
            f.write("%s\t%d\t%s\n" % (path, no, text))
    with io.open("/tmp/misra_manual.txt", "w", encoding="utf-8") as f:
        for path, no, kind, note in manual:
            f.write("%s\t%d\t%s\t%s\n" % (path, no, kind, note))
    print("fixed:", fixed, "manual:", len(manual))


if __name__ == "__main__":
    main()
