#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Scan libcore for functions that dereference an [in] pointer parameter
before checking it for nullptr."""
import os
import re
import sys

ROOTS = [
    "/home/xilong/como/como/libcore/src",
    "/home/xilong/como/como/libcore/inc",
]

# function definition that starts a body: RetType Class::Name(...)
DEF = re.compile(
    r"^(?:[A-Za-z_][A-Za-z0-9_:<>\*&\s]*?)\b"
    r"([A-Za-z_][A-Za-z0-9_]*)::([A-Za-z_~][A-Za-z0-9_]*)\s*\(", re.M)

# a parameter that is a raw object pointer: /* [in] */ Foo* name
PARAM = re.compile(r"/\*\s*\[\s*in\s*\]\s*\*/\s*"
                   r"(?:const\s+)?([A-Za-z_][A-Za-z0-9_]*)\s*\*\s*([A-Za-z_][A-Za-z0-9_]*)")

SKIP_TYPES = {"char", "void", "Byte", "Char", "Boolean", "Integer", "Long",
              "Float", "Double", "Short", "HANDLE", "ECode"}

BRACE_OPEN = {"(": ")", "[": "{", "{": "}"}


def find_body_start(text, i):
    """i points just after the '(' of the signature; return index of '{' that
    opens the body, or -1 if the function ends with ';' (declaration)."""
    depth = 1
    while i < len(text):
        c = text[i]
        if c == "(":
            depth += 1
        elif c == ")":
            depth -= 1
            if depth == 0:
                # skip to '{' or ';'
                j = i + 1
                while j < len(text) and text[j] in " \t\r\n":
                    j += 1
                if j < len(text) and text[j] == "{":
                    return j
                return -1
        i += 1
    return -1


def match_brace(text, i):
    """i is at '{'; return index of matching '}'."""
    depth = 0
    while i < len(text):
        c = text[i]
        if c == "{":
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0:
                return i
        i += 1
    return len(text) - 1


def line_of(text, idx):
    return text.count("\n", 0, idx) + 1


def scan_file(path):
    with open(path, encoding="utf-8", errors="replace") as f:
        text = f.read()
    findings = []
    for m in DEF.finditer(text):
        # require the '(' right after the name to be the signature start
        sig_start = m.end() - 1
        body_at = find_body_start(text, sig_start + 1)
        if body_at < 0:
            continue
        sig = text[sig_start:body_at]
        params = [(t, n) for (t, n) in PARAM.findall(sig)
                  if t not in SKIP_TYPES]
        if not params:
            continue
        body_end = match_brace(text, body_at)
        body = text[body_at:body_end + 1]
        cls, fun = m.group(1), m.group(2)
        for ptype, pname in params:
            # first dereference of pname in the body
            use = re.search(r"\b" + re.escape(pname) + r"\s*(->|\.\w)", body)
            if not use:
                continue
            head = body[:use.start()]
            flat = head.replace(" ", "").replace("\t", "").replace("\r", "").replace("\n", "")
            checked = (p in flat for p in
                       (pname + "==nullptr", "nullptr==" + pname,
                        pname + "!=nullptr", "nullptr!=" + pname,
                        pname + "==NULL", "NULL==" + pname,
                        pname + "==this", "this==" + pname, "isNull(" + pname,
                        "VALIDATE_NOT_NULL(" + pname + ")",
                        "VALIDATE_NOT_NULL(((IInterface*)" + pname + "))",
                        "VALIDATE_NOT_NULL((" + pname + "))"))
            # a guard anywhere before the first use counts
            if any(checked):
                continue
            findings.append({
                "file": path, "line": line_of(text, body_at) - line_of(text, body_at) + line_of(text, m.start()),
                "fn_line": line_of(text, m.start()),
                "use_line": line_of(text, body_at + use.start()),
                "cls": cls, "fun": fun, "param": pname, "ptype": ptype,
                "first_use": body[max(0, use.start() - 40):use.end() + 40].replace("\n", " "),
            })
    return findings


def main():
    out = []
    for root in ROOTS:
        for dirpath, _, files in os.walk(root):
            for name in files:
                if name.endswith((".cpp", ".h")):
                    out.extend(scan_file(os.path.join(dirpath, name)))
    for f in out:
        print("%s:%d: %s::%s: [in] %s* %s first used at line %d: %s"
              % (os.path.relpath(f["file"], "/home/xilong/como/como"),
                 f["fn_line"], f["cls"], f["fun"], f["ptype"], f["param"],
                 f["use_line"], f["first_use"].strip()[:110]))
    print("---- %d findings" % len(out))


if __name__ == "__main__":
    main()
