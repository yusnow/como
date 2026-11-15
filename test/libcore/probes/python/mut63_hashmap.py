# Mutations for libcore/src/como/util/HashMap.cpp, judged by testHashMap
# (test/libcore/como/util/hashmap, 61 cases) and the 3640 rows of Java truth it
# carries.
#
#   python3 test/libcore/probes/python/mutate.py \
#       test/libcore/probes/python/mut63_hashmap.py

BINARY = "libcore/como/util/hashmap/testHashMap"
TARGET = "testHashMap"
FILTER = ""

SRC = "libcore/src/como/util/HashMap.cpp"

MUTATIONS = [
    # The bucket is picked with a mask one bit short: two bins become one.
    ("get-mask-one-bit-short",
     SRC,
     """    AutoPtr<Node> first = tab[(n - 1) & hash];""",
     """    AutoPtr<Node> first = tab[(n - 2) & hash];"""),

    # The same, on the way in: what is put in lands where a get will not look.
    ("put-mask-one-bit-short",
     SRC,
     """    Integer n = tab.GetLength();
    Integer i = (n - 1) & hash;""",
     """    Integer n = tab.GetLength();
    Integer i = (n - 2) & hash;"""),

    # A table is made one place smaller than it should be at the powers of two
    # the rounding lands on.
    ("table-size-for-one-short",
     SRC,
     """    Integer n = cap - 1;""",
     """    Integer n = cap - 2;"""),

    # A get that ignores the key's hash: it looks in the first bin only.
    ("get-ignores-the-hash",
     SRC,
     """    FAIL_RETURN(GetNode(keyHash, key, e));""",
     """    FAIL_RETURN(GetNode(0, key, e));"""),

    # The first node of a bin is never compared.
    ("get-skips-the-first-node",
     SRC,
     """    AutoPtr<IInterface> k = first->mKey;
    Boolean keySame = false;
    if (first->mHash == hash) {
        FAIL_RETURN(ElementEquals(key, k, keySame));
        if (keySame) {
            node = first;
            return NOERROR;
        }
    }""",
     """    AutoPtr<IInterface> k = first->mKey;
    Boolean keySame = false;
    if (false) {
        FAIL_RETURN(ElementEquals(key, k, keySame));
        if (keySame) {
            node = first;
            return NOERROR;
        }
    }"""),

    # The count goes up even when nothing was put in.
    ("count-goes-up-every-time",
     SRC,
     """    if (++mSize > mThreshold) {""",
     """    mSize = mSize + 2;

    if (mSize > mThreshold) {"""),

    # A removal does not take the count down.
    ("count-stays-on-a-removal",
     SRC,
     """    --mSize;""",
     """    mSize = mSize;"""),

    # PutAll takes a map that is not there.
    ("put-all-takes-nothing",
     SRC,
     """    if (nullptr == m) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    return PutMapEntries(m, true);""",
     """    return PutMapEntries(m, true);"""),

    # What a removal answers is not kept alive for the caller.
    ("removal-answers-a-borrowed-reference",
     SRC,
     """    if (nullptr != prevValue) {
        *prevValue = (nullptr == e) ? nullptr : e->mValue;
        REFCOUNT_ADD(*prevValue);
    }""",
     """    if (nullptr != prevValue) {
        *prevValue = (nullptr == e) ? nullptr : e->mValue;
    }"""),
]
