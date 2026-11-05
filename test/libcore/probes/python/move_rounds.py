import io

PATH = "/home/xilong/como/como/test/libcore/como/util/concurrent/soak/main.cpp"
src = io.open(PATH, encoding="utf-8").read()

start_marker = "\n//-------------------------------------------------------------------------\n// The round over the boxes with stamps and marks and slots\n"
end_marker = "    found.putInQueues += expected;\n}\n"

start = src.index(start_marker)
end = src.index(end_marker, start) + len(end_marker)
block = src[start:end]
src = src[:start] + src[end:]

# insert at top level: right after the end of RoundOverTheSetsAndTheCounters,
# which is the line "    found.putInQueues += expected;\n}\n" that precedes the
# run-loop function. Find the FIRST occurrence of that closing shape before the
# call site anchor.
call_anchor = "        RoundOverTheCopiesAndTheKeys(asked.threads, number, found);"
call_at = src.index(call_anchor)
head = src[:call_at]
tail = src[call_at:]
# the last "}\n" before the run-loop function definition; find the run-loop
# function's definition start
import re
m = None
for mm in re.finditer(r"\nstatic [A-Za-z]+ [A-Za-z]+\(", head):
    m = mm
insert_at = head.rindex("\n", 0, m.start())  # line break before "static"
# actually insert before the blank line preceding that definition:
nl = head.rindex("\n", 0, insert_at)
src = head[:nl+1] + block + "\n" + head[nl+1:] + tail

# NowNanos: define near the top (after the includes' usings, before the first
# function). Find the first "^static" or "^struct" and insert before it.
if "static Long NowNanos()" not in src:
    first_fn = re.search(r"\n(static [A-Za-z]+ [A-Za-z]+\(|struct WhatIsAsked)", src)
    helper = """
/** The clock the delays are read against. */
static Long NowNanos()
{
    return (Long)std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
}
"""
    src = src[:first_fn.start()+1] + helper + src[first_fn.start()+1:]

src = src.replace("        return E_NULL_POINTER_EXCEPTION;",
                  "        return como::core::E_NULL_POINTER_EXCEPTION;")
io.open(PATH, "w", encoding="utf-8", newline="").write(src)
print("moved")
