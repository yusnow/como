# Mutations for libcore/src/como/io/charset/CharsetDecoderICU.cpp, judged by
# the 196 rows of Java truth in test/libcore/como/io/charset/coder.
#
#   python3 test/libcore/probes/python/mutate.py \
#       test/libcore/probes/python/mut62_decoder.py

BINARY = "libcore/como/io/charset/coder/testCharsetCoder"
TARGET = "testCharsetCoder"
FILTER = ""

SRC = "libcore/src/como/io/charset/CharsetDecoderICU.cpp"

MUTATIONS = [
    # An input that has nothing left is treated as if it had something.
    ("empty-input-is-read-anyway",
     SRC,
     """    Boolean hasRemaining = false;
    if (IBuffer::Probe(bb)->HasRemaining(hasRemaining), !hasRemaining) {""",
     """    Boolean hasRemaining = false;
    if (IBuffer::Probe(bb)->HasRemaining(hasRemaining), hasRemaining) {"""),

    # Not being at the end of the input no longer answers underflow: the loop
    # walks on into a converter that has nothing to give.
    ("no-end-of-input-still-reads",
     SRC,
     """        if (!endOfInput) {
            result = CoderResult::GetUNDERFLOW();
            return NOERROR;
        }""",
     """        if (false) {
            result = CoderResult::GetUNDERFLOW();
            return NOERROR;
        }"""),

    # What was left over is handed out whole, whatever room there is.
    ("pending-ignores-the-room",
     SRC,
     """        Integer take = (room < mPendingNumber) ? room : mPendingNumber;""",
     """        Integer take = mPendingNumber;"""),

    # What was handed out is not taken off the pending count.
    ("pending-is-never-shortened",
     SRC,
     """            mPendingNumber -= take;""",
     """            mPendingNumber -= 0;"""),

    # A malformed sequence is answered as an unmappable character, and the
    # other way round: the two kinds of refusal are what the table asks about.
    ("malformed-and-unmappable-are-swapped",
     SRC,
     """            result = CoderResult::UnmappableForLength(InvalidLength(mData[INVALID_BYTE_COUNT]));
        } else if (error == ICU::U_ILLEGAL_CHAR_FOUND_) {
            result = CoderResult::MalformedForLength(InvalidLength(mData[INVALID_BYTE_COUNT]));""",
     """            result = CoderResult::MalformedForLength(InvalidLength(mData[INVALID_BYTE_COUNT]));
        } else if (error == ICU::U_ILLEGAL_CHAR_FOUND_) {
            result = CoderResult::UnmappableForLength(InvalidLength(mData[INVALID_BYTE_COUNT]));"""),

    # The length of a refused sequence is always said to be one.
    ("refused-length-is-always-one",
     SRC,
     """            result = CoderResult::MalformedForLength(InvalidLength(mData[INVALID_BYTE_COUNT]));
        } else if (error == ICU::U_TRUNCATED_CHAR_FOUND_) {""",
     """            result = CoderResult::MalformedForLength(InvalidLength(1));
        } else if (error == ICU::U_TRUNCATED_CHAR_FOUND_) {"""),

    # The output position is not written when the converter itself fails, so a
    # caller reads a buffer that looks empty after a refusal.
    ("output-position-not-written-on-failure",
     SRC,
     """    if (FAILED(ec)) {
        SetPosition(bb);
        SetPosition(cb);
        return ec;
    }""",
     """    if (FAILED(ec)) {
        SetPosition(bb);
        return ec;
    }"""),

    # A sequence cut off by the end of the input is answered as one that could
    # not be mapped, not as one that was cut off.
    ("truncated-answered-as-unmappable",
     SRC,
     """        } else if (error == ICU::U_TRUNCATED_CHAR_FOUND_) {
            // What is left is the beginning of a sequence that the end of the
            // input says will never be finished.
            result = CoderResult::MalformedForLength(InvalidLength(mData[INVALID_BYTE_COUNT]));""",
     """        } else if (error == ICU::U_TRUNCATED_CHAR_FOUND_) {
            // What is left is the beginning of a sequence that the end of the
            // input says will never be finished.
            result = CoderResult::UnmappableForLength(InvalidLength(mData[INVALID_BYTE_COUNT]));"""),
]
