# Mutations for libcore/src/como/util/concurrent/ConcurrentHashMap.cpp,
# judged by testConcurrentHashMap (test/libcore/como/util/concurrent/
# concurrenthashmap, 47 cases) and, for the ones about growing, by the soak's
# "lost from maps" judge.
#
#   python3 test/libcore/probes/python/mutate.py \
#       test/libcore/probes/python/mut61_chm.py

BINARY = "libcore/como/util/concurrent/concurrenthashmap/testConcurrentHashMap"
TARGET = "testConcurrentHashMap"
FILTER = ""

SRC = "libcore/src/como/util/concurrent/ConcurrentHashMap.cpp"

MUTATIONS = [
    # The spread stops folding the high half into the low one: the bins it
    # lands on are the same for keys that differ only above the table's width.
    ("spread-keeps-the-high-half",
     SRC,
     """    Integer h = Spread(static_cast<Integer>(rawHash));
    tab = ReadTheMapTable();
    if (!tab.IsNull() && (n = tab.GetLength()) > 0 && nullptr != (e = TabAt(tab, (n - 1) & h))) {""",
     """    Integer h = static_cast<Integer>(rawHash);
    tab = ReadTheMapTable();
    if (!tab.IsNull() && (n = tab.GetLength()) > 0 && nullptr != (e = TabAt(tab, (n - 1) & h))) {"""),

    # A table size that is one short of a power of two.
    ("table-size-for-one-short",
     SRC,
     """    Integer n = c - 1;
    n |= ((UInteger)n) >> 1;""",
     """    Integer n = c - 2;
    n |= ((UInteger)n) >> 1;"""),

    # The spread stops at 8 bits, so a capacity above 256 gets a table that is
    # not the one asked for.
    ("table-size-for-stops-at-8",
     SRC,
     """    n |= ((UInteger)n) >> 16;
    return (n < 0) ? 1 :""",
     """    n |= ((UInteger)n) >> 8;
    return (n < 0) ? 1 :"""),

    # The bucket is picked with a mask that is one bit short: two bins share one.
    ("get-mask-one-bit-short",
     SRC,
     """    if (!tab.IsNull() && (n = tab.GetLength()) > 0 && nullptr != (e = TabAt(tab, (n - 1) & h))) {""",
     """    if (!tab.IsNull() && (n = tab.GetLength()) > 0 && nullptr != (e = TabAt(tab, (n - 2) & h))) {"""),

    # Remove takes a key that is not there.
    ("remove-does-not-ask-for-the-key",
     SRC,
     """    if (nullptr == key) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    return ReplaceNode(key, nullptr, nullptr, prevValue);""",
     """    return ReplaceNode(key, nullptr, nullptr, prevValue);"""),

    # Put takes a key or a value that is not there.
    ("put-takes-nothing",
     SRC,
     """    if (nullptr == key || nullptr == value) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }""",
     """    if (false) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }"""),

    # PutIfAbsent replaces what is there.
    ("put-if-absent-replaces",
     SRC,
     """                                if (!onlyIfAbsent) {""",
     """                                if (true) {"""),

    # The count goes up on a removal.
    ("count-goes-the-wrong-way",
     SRC,
     """                        AddCount(-1ll, -1);""",
     """                        AddCount(1ll, -1);"""),

    # ContainsValue takes a value that is not there.
    ("contains-value-takes-nothing",
     SRC,
     """    if (nullptr == value) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    TableInHand t(ReadTheMapTable());""",
     """    TableInHand t(ReadTheMapTable());"""),

    # A count that went negative is answered as it stands.
    ("mapping-count-answers-a-negative",
     SRC,
     """    Long n = SumCount();
    count = (n < 0ll) ? 0ll : n;""",
     """    Long n = SumCount();
    count = n;"""),

    # Clear leaves the count where it was.
    ("clear-forgets-the-count",
     SRC,
     """    AddCount(delta, -1);""",
     """    (void)delta;"""),
]
