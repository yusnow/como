import io
import re

PATH = "/home/xilong/como/como/libcore/src/como/util/AbstractCollection.cpp"
src = io.open(PATH, encoding="utf-8", newline="").read()
lines = src.split("\n")

out = []
i = 0
fixed = 0
while i < len(lines):
    line = lines[i]
    m = re.match(r"^(\s*)while \(it->HasNext\(hasNext\), hasNext\) \{$", line)
    if m:
        indent = m.group(1)
        depth = 1
        j = i + 1
        while j < len(lines) and depth > 0:
            depth += lines[j].count("{") - lines[j].count("}")
            j += 1
        body = lines[i + 1 : j - 1]
        body = [
            b.replace("            it->Next(e);", "            FAIL_RETURN(it->Next(e));")
             .replace("        it->Next(e);", "        FAIL_RETURN(it->Next(e);")
            for b in body
        ]
        k = len(body) - 1
        while k >= 0 and body[k].strip() == "":
            k -= 1
        last = body[k].strip() if k >= 0 else ""
        if not last.startswith("return") and "FAIL_RETURN(it->HasNext(hasNext));" not in body[k]:
            ins = indent + "    " + "FAIL_RETURN(it->HasNext(hasNext));"
            body = body[:k + 1] + [ins] + body[k + 1:]
        out.append(indent + "FAIL_RETURN(it->HasNext(hasNext));")
        out.append(indent + "while (hasNext) {")
        out.extend(body)
        out.append(lines[j - 1])
        i = j
        fixed += 1
        continue
    out.append(line)
    i += 1

io.open(PATH, "w", encoding="utf-8", newline="").write("\n".join(out))
print("fixed loops:", fixed)
