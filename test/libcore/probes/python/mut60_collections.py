# Mutations for libcore/src/como/util/Collections.cpp, judged by
# testCollections (test/libcore/como/util/collections, 107 cases).
#
#   python3 test/libcore/probes/python/mutate.py \
#       test/libcore/probes/python/mut60_collections.py

BINARY = "libcore/como/util/collections/testCollections"
TARGET = "testCollections"
FILTER = ""

SRC = "libcore/src/como/util/Collections.cpp"

MUTATIONS = [
    # Fill writes every place but the last.
    ("fill-stops-one-short",
     SRC,
     """    Integer size = 0;
    FAIL_RETURN(list->GetSize(size));
    for (Integer i = 0;  i < size;  i++) {
        FAIL_RETURN(list->Set(i, obj, nullptr));
    }""",
     """    Integer size = 0;
    FAIL_RETURN(list->GetSize(size));
    for (Integer i = 0;  i < size - 1;  i++) {
        FAIL_RETURN(list->Set(i, obj, nullptr));
    }"""),

    # Fill takes a list that is not there.
    ("fill-does-not-ask-for-the-list",
     SRC,
     """    if (nullptr == list) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    Integer size = 0;
    FAIL_RETURN(list->GetSize(size));
    for (Integer i = 0;  i < size;  i++) {
        FAIL_RETURN(list->Set(i, obj, nullptr));""",
     """    Integer size = 0;
    FAIL_RETURN(list->GetSize(size));
    for (Integer i = 0;  i < size;  i++) {
        FAIL_RETURN(list->Set(i, obj, nullptr));"""),

    # Copy refuses a destination that is exactly as long as the source.
    ("copy-refuses-an-exact-fit",
     SRC,
     """    if (places < things) {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }""",
     """    if (places <= things) {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }"""),

    # Copy leaves the last element of the source where it was.
    ("copy-leaves-the-last-one",
     SRC,
     """    for (Integer i = 0;  i < things;  i++) {
        AutoPtr<IInterface> one;
        FAIL_RETURN(source->Get(i, one));
        FAIL_RETURN(destination->Set(i, one, nullptr));
    }""",
     """    for (Integer i = 0;  i + 1 < things;  i++) {
        AutoPtr<IInterface> one;
        FAIL_RETURN(source->Get(i, one));
        FAIL_RETURN(destination->Set(i, one, nullptr));
    }"""),

    # Rotate turns the wrong way for a negative distance.
    ("rotate-turns-the-wrong-way",
     SRC,
     """    Integer steps = distance % size;
    if (steps < 0) {
        steps += size;
    }""",
     """    Integer steps = distance % size;
    if (steps < 0) {
        steps -= size;
    }"""),

    # Rotate walks past the end of the list.
    ("rotate-walks-past-the-end",
     SRC,
     """        do {
            at += steps;
            if (at >= size) {""",
     """        do {
            at += steps;
            if (at > size) {"""),

    # Binary search rounds the middle up instead of down.
    ("binary-search-midpoint-up",
     SRC,
     """        Integer mid = low + ((high - low) / 2);""",
     """        Integer mid = low + ((high - low + 1) / 2);"""),

    # A key that is not there is answered as a place that is there.
    ("binary-search-answers-the-place-itself",
     SRC,
     """    index = -low - 1;
    return NOERROR;""",
     """    index = low;
    return NOERROR;"""),

    # Swap reads the second place after writing it.
    ("swap-writes-before-it-reads",
     SRC,
     """    FAIL_RETURN(list->Get(i, e1));
    FAIL_RETURN(list->Set(j, e1, &e2));
    return list->Set(i, e2);""",
     """    FAIL_RETURN(list->Get(i, e1));
    FAIL_RETURN(list->Set(i, e1));
    return list->Set(j, e1);"""),

    # Fill does not refuse a list that is not there, but takes the answer of
    # GetSize for the answer of the call.
    ("fill-answers-the-wrong-code",
     SRC,
     """    Integer size = 0;
    FAIL_RETURN(list->GetSize(size));
    for (Integer i = 0;  i < size;  i++) {
        FAIL_RETURN(list->Set(i, obj, nullptr));
    }

    return NOERROR;""",
     """    Integer size = 0;
    list->GetSize(size);
    for (Integer i = 0;  i < size;  i++) {
        list->Set(i, obj, nullptr);
    }

    return NOERROR;"""),

    # ReplaceAll says it replaced something when it did not.
    ("replace-all-always-says-yes",
     SRC,
     """    result = false;

    Integer size = 0;
    FAIL_RETURN(list->GetSize(size));
    for (Integer i = 0;  i < size;  i++) {""",
     """    result = true;

    Integer size = 0;
    FAIL_RETURN(list->GetSize(size));
    for (Integer i = 0;  i < size;  i++) {"""),

    # ReplaceAll replaces the elements that are not the old value.
    ("replace-all-keeps-the-old-one",
     SRC,
     """        FAIL_RETURN(ElementEquals(oldValue, one.Get(), same));
        if (!same) {
            continue;
        }""",
     """        FAIL_RETURN(ElementEquals(oldValue, one.Get(), same));
        if (same) {
            continue;
        }"""),
]
