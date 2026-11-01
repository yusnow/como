#include <comosp.h>
#include <comoobj.h>
#include <CircleBuffer.h>
#include <gtest/gtest.h>

#include <cstdlib>
#include <deque>
#include <string>
#include <vector>
#include <random>
#include <atomic>
#include <chrono>
#include <thread>

using namespace como;

#define MAX_SIZE 201

namespace {

/**
 * What CircleBuffer says it is: a place of a fixed size that keeps what is put
 * into it in the order it was put in, gives up the oldest of it when there is
 * not room for what is being put in, and hands out what is in it when asked,
 * as much as was asked for or as much as there is, whichever is less.
 *
 * This is that, written as plainly as it can be - a queue of bytes - so that
 * whatever the buffer answers can be held against it. Two answers are asked of
 * both: how much is in it, and what comes out of it.
 */
class PlainBuffer
{
public:
    explicit PlainBuffer(size_t capacity)
        : mCapacity(capacity)
    {}

    int Write(const char* buf, int count)
    {
        if (count <= 0) {
            return 0;
        }

        // What cannot be kept whole is kept from its end.
        if (count > (int)mCapacity) {
            buf += count - (int)mCapacity;
            count = (int)mCapacity;
        }

        if ((int)(mCapacity - mBytes.size()) < count) {
            // clear some buffer to hold new content
            DiscardedRead(count - (int)(mCapacity - mBytes.size()));
        }

        for (int i = 0;  i < count;  i++) {
            mBytes.push_back(buf[i]);
        }
        return count;
    }

    int Read(char* buf, int count)
    {
        if (count <= 0) {
            return 0;
        }

        int n = (int)std::min((size_t)count, mBytes.size());
        for (int i = 0;  i < n;  i++) {
            buf[i] = mBytes.front();
            mBytes.pop_front();
        }
        return n;
    }

    int DiscardedRead(int count)
    {
        if (count > (int)mCapacity) {
            return -1;
        }

        int n = (int)std::min((size_t)count, mBytes.size());
        for (int i = 0;  i < n;  i++) {
            mBytes.pop_front();
        }
        return n;
    }

    void Clear()
    {
        mBytes.clear();
    }

    size_t GetLength() const
    {
        return mBytes.size();
    }

private:
    size_t mCapacity;
    std::deque<char> mBytes;
};

/**
 * Whatever is written is a run of bytes that goes on from where the run before
 * it ended, so that no two of them are the same and the order they come out in
 * is a thing that can be asked about.
 */
class ByteStream
{
public:
    char Next()
    {
        return (char)(mNext++ & 0xFF);
    }

private:
    unsigned int mNext = 1;
};

} // namespace

#ifdef __GNUC__
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wstringop-overflow"
#endif

// Test 1: CircleBuffer constructor
TEST(CircleBuffer, testConstructor)
{
    CircleBuffer<char> *circleBuf;

    circleBuf = new CircleBuffer<char>(MAX_SIZE);
    ASSERT_NE(nullptr, circleBuf);

    delete circleBuf;
}

// Test 2: CircleBuffer::Write
TEST(CircleBuffer, testWrite)
{
    CircleBuffer<char> *circleBuf;

    circleBuf = new CircleBuffer<char>(MAX_SIZE);
    ASSERT_NE(nullptr, circleBuf);

    const char testBuf[320] = "1234567890abcdeABCD";
    int ret;

    // count <= 0
    ret = circleBuf->Write(testBuf, 0);
    EXPECT_EQ(ret, 0);
    circleBuf->Clear();

    // count > MAX_SIZE
    // What cannot be kept whole is kept from its end, so the newest
    // MAX_SIZE byte(s) of it go in. This line used to ask for - and get -
    // nothing at all: every write that asked for more than half of the room was
    // turned away with a 0, as though the caller had asked for nothing.
    ret = circleBuf->Write(testBuf, 300);
    EXPECT_EQ(ret, MAX_SIZE);
    circleBuf->Clear();

    // Write 20-size testBuf * 10 into circleBuf.
    for (int i = 0; i < 10; i++) {
        ret = circleBuf->Write(testBuf, 20);
        EXPECT_EQ(ret, 20);
    }

    // After circleBuf is full, write 10-size testBuf * 10 into circleBuf.
    for (int i = 0; i < 10; i++) {
        ret = circleBuf->Write(testBuf, 10);
        EXPECT_EQ(ret, 10);
    }

    delete circleBuf;
}

// Test 3: CircleBuffer::Read
TEST(CircleBuffer, testRead)
{
    CircleBuffer<char> *circleBuf;

    circleBuf = new CircleBuffer<char>(MAX_SIZE);
    ASSERT_NE(nullptr, circleBuf);

    char testBuf[20] = "1234567890abcdeABCD";
    char buf[MAX_SIZE];
    int ret;

    // circleBuf is empty.
    ret = circleBuf->Read(testBuf, 20);
    EXPECT_EQ(ret, 0);
    circleBuf->Clear();

    // Write 20-size testBuf * 10 into circleBuf.
    for (int i = 0; i < 10; i++) {
        ret = circleBuf->Write(testBuf, 20);
    }

    // count <= 0
    ret = circleBuf->Read(testBuf, 0);
    EXPECT_EQ(ret, 0);
    //circleBuf->Clear();

    // Read 10-size buf * 20 from circleBuf.
    buf[10] = '\0';
    for (int i = 0; i < 20; i++) {
        ret = circleBuf->Read(buf, 10);
        EXPECT_EQ(ret, 10);
        if (i % 2 == 0)
            EXPECT_STREQ(buf, "1234567890");
        else
            EXPECT_STREQ(buf, "abcdeABCD");
        if (i < 19)
            EXPECT_EQ(circleBuf->isEmpty(), false);
        else
            EXPECT_EQ(circleBuf->isEmpty(), true);
    }

    delete circleBuf;
}

// Test 4: CircleBuffer::DiscardedRead
TEST(CircleBuffer, testDiscardedRead)
{
    CircleBuffer<char> *circleBuf;

    circleBuf = new CircleBuffer<char>(MAX_SIZE);
    ASSERT_NE(nullptr, circleBuf);

    const char testBuf[20] = "1234567890abcdeABCD";
    char buf[MAX_SIZE];
    int ret;

    // (1) Write 14-size testBuf into circleBuf.
    // (2) DiscardedRead 10 character.
    // (3) Write 16-size testBuf into circleBuf.
    // (1)->(2)->(3)->(1)->(2)->(3)->... This loop will execute 10 times.
    for (int i = 0; i < 10; i++) {
        if(i % 2 == 0) {
            ret = circleBuf->Write(testBuf, 14);
            EXPECT_EQ(ret, 14);
            ret = circleBuf->DiscardedRead(10);
            EXPECT_EQ(ret, 10);
        }
        else {
            ret = circleBuf->Write(testBuf, 16);
            EXPECT_EQ(ret, 16);
        }
    }

    // Read 20-size buf * 10 from circleBuf.
    buf[20] = '\0';
    for (int i = 0;  i < 10;  i++) {
        ret = circleBuf->Read(buf, 20);
        //EXPECT_STREQ(buf, "12341234567890abcdeA");
    }
    EXPECT_EQ(circleBuf->isEmpty(), true);

    delete circleBuf;
}

// Test 5: CircleBuffer::Write(String), CircleBuffer::ReadString
TEST(CircleBuffer, testWRString)
{
    CircleBuffer<char> *circleBuf;

    circleBuf = new CircleBuffer<char>(MAX_SIZE);
    ASSERT_NE(nullptr, circleBuf);

    como::String testBuf = "123456789\0abcdeABCD";
    como::String buf = "";
    int ret;

    // Write 20-size testBuf * 10 into circleBuf.
    for (int i = 0;  i < 10;  i++) {
        ret = circleBuf->Write(testBuf);
        EXPECT_EQ(ret, 10);
    }

    // Read 10-size buf * 20 from circleBuf.
    for (int i = 0;  i < 10;  i++) {
        ret = circleBuf->ReadString(buf);
        /**
          * EXPECT_EQ(ret, 10);
          * The length ReadString() returned is the length of the data as read,
          * not the length of the string.
          */
        EXPECT_STREQ(buf.string(), "123456789");
        EXPECT_EQ(circleBuf->isEmpty(), true);
}

    delete circleBuf;
}

#ifdef __GNUC__
#pragma GCC diagnostic pop
#endif

/**
 * What is asked of a buffer that keeps bytes is that the bytes that come out of
 * it are the bytes that went into it, in the order they went in, however many
 * of them there were and wherever the writing and the reading happened to be
 * inside it. Every case above asks only what the answers were - how much was
 * written, how much was read - and never what came out; this one asks both, of
 * a buffer of every size, against the queue of bytes written out above.
 */
TEST(CircleBuffer, WhateverIsWrittenComesBackInThatOrder)
{
    /**
     * The seed is said, and it can be said from outside
     * (CIRCLEBUFFER_SEED=<n>), so that a run that does not agree is a run that
     * can be had again and looked at.
     */
    const char* seedText = getenv("CIRCLEBUFFER_SEED");
    const unsigned int seed = (nullptr != seedText) ?
                                        (unsigned int)atoi(seedText) : 20260930u;
    printf("[ CircleBuffer ] seed: %u\n", seed);

    const size_t sizes[] = { 3, 4, 5, 8, 9, 16, 17, 64, 201, 1000 };

    for (size_t s = 0;  s < sizeof(sizes) / sizeof(sizes[0]);  s++) {
        const size_t size = sizes[s];
        CircleBuffer<char>* circleBuf = new CircleBuffer<char>(size);
        ASSERT_NE(nullptr, circleBuf);
        ASSERT_EQ(NOERROR, ECode_CircleBuffer(circleBuf));

        PlainBuffer plain(size);
        ByteStream bytes;
        std::mt19937 rng(seed + (unsigned int)size * 7919u);
        Boolean agree = true;

        for (int step = 0;  (step < 3000) && agree;  step++) {
            const int op = (int)(rng() % 100u);

            if (op < 50) {
                // Write, of a size that is sometimes more than half of the
                // buffer - which is a size the buffer turns away.
                int count = (int)(rng() % (size + 2));
                std::vector<char> src(count > 0 ? count : 1);
                for (int i = 0;  i < count;  i++) {
                    src[i] = bytes.Next();
                }

                const int got = circleBuf->Write(src.data(), count);
                const int want = plain.Write(src.data(), count);
                if (got != want) {
                    printf("[ CircleBuffer ] size %zu step %d: Write(%d)"
                                    " answered %d, a queue answers %d\n",
                                    size, step, count, got, want);
                    agree = false;
                }
            }
            else if (op < 80) {
                // Read, of a size that is sometimes more than is in it.
                int count = 1 + (int)(rng() % (size + 8));
                std::vector<char> got(count), want(count);

                const int gotN = circleBuf->Read(got.data(), count);
                const int wantN = plain.Read(want.data(), count);
                if ((gotN != wantN) ||
                            (0 != memcmp(got.data(), want.data(),
                                                (wantN > 0) ? wantN : 0))) {
                    printf("[ CircleBuffer ] size %zu step %d: Read(%d)"
                                    " answered %d byte(s), a queue answers %d\n",
                                    size, step, count, gotN, wantN);
                    agree = false;
                }
            }
            else if (op < 90) {
                int count = 1 + (int)(rng() % (size + 8));
                const int got = circleBuf->DiscardedRead(count);
                const int want = plain.DiscardedRead(count);
                if (got != want) {
                    printf("[ CircleBuffer ] size %zu step %d:"
                                    " DiscardedRead(%d) answered %d,"
                                    " a queue answers %d\n",
                                    size, step, count, got, want);
                    agree = false;
                }
            }
            else if (op < 93) {
                circleBuf->Clear();
                plain.Clear();
            }

            if ((int)circleBuf->GetLength() != (int)plain.GetLength()) {
                printf("[ CircleBuffer ] size %zu step %d: it holds %d,"
                                " a queue holds %d\n",
                                size, step, (int)circleBuf->GetLength(),
                                (int)plain.GetLength());
                agree = false;
            }
        }

        /**
         * What is left in it comes out, and it is the same bytes in the same
         * order as what is left in the queue.
         */
        if (agree) {
            std::vector<char> got(size + 16), want(size + 16);
            const int gotN = circleBuf->Read(got.data(), (int)got.size());
            const int wantN = plain.Read(want.data(), (int)want.size());
            if ((gotN != wantN) ||
                        (0 != memcmp(got.data(), want.data(),
                                            (wantN > 0) ? wantN : 0))) {
                printf("[ CircleBuffer ] size %zu: what was left came out as"
                                " %d byte(s), a queue gives %d\n",
                                size, gotN, wantN);
                agree = false;
            }
            if (! circleBuf->isEmpty()) {
                printf("[ CircleBuffer ] size %zu: it says it is not empty"
                                " after everything came out of it\n", size);
                agree = false;
            }
        }

        EXPECT_TRUE(agree) << "size " << size << ", seed " << seed;
        delete circleBuf;

        if (! agree) {
            break;
        }
    }
}

/**
 * Half of the room is not the most of it that can be asked for, and turning a
 * write away for asking for more than half is turning away what there is room
 * for: this is the buffer the monitor keeps its log lines in (32 KB), and a line
 * of more than 16 KB was going in as nothing at all - and being answered as
 * though it had been written - whether or not anything else was in it.
 *
 * What cannot be kept whole is kept from its end: what is being written now is
 * what is wanted in time.
 */
TEST(CircleBuffer, MoreThanHalfOfTheRoomCanBeAskedForWhenTheRoomIsThere)
{
    /**
     * Nothing else is in it, so what is written has nowhere to go but in.
     */
    CircleBuffer<char>* circleBuf = new CircleBuffer<char>(64);
    ASSERT_NE(nullptr, circleBuf);

    std::vector<char> line(40, 'q');
    EXPECT_EQ(40, circleBuf->Write(line.data(), 40));
    EXPECT_EQ(40, circleBuf->GetLength());

    char got[64];
    EXPECT_EQ(40, circleBuf->Read(got, sizeof(got)));
    EXPECT_EQ(0, memcmp(got, line.data(), 40));

    /**
     * All of it but one byte can be asked for, and after that it says it is full
     * rather than that it says nothing was written into it.
     */
    std::vector<char> whole(64, 'w');
    EXPECT_EQ(64, circleBuf->Write(whole.data(), 64));
    EXPECT_EQ(64, circleBuf->GetLength());
    EXPECT_TRUE(circleBuf->isFull());

    /**
     * Longer than the room itself: the newest of it is what is kept, which is
     * the end of what was written.
     */
    CircleBuffer<char>* small = new CircleBuffer<char>(8);
    ASSERT_NE(nullptr, small);

    std::vector<char> tooLong(20);
    for (int i = 0;  i < 20;  i++) {
        tooLong[i] = (char)('a' + i);
    }
    EXPECT_EQ(8, small->Write(tooLong.data(), 20));
    EXPECT_EQ(8, small->GetLength());

    char rest[8];
    EXPECT_EQ(8, small->Read(rest, sizeof(rest)));
    EXPECT_EQ(0, memcmp(rest, tooLong.data() + 12, 8));

    delete circleBuf;
    delete small;
}

/**
 * Nothing in it is nothing to give up, and giving up what is not there is not
 * something that leaves it holding bytes: a buffer that has never been written
 * into has no length, and does not get one from being asked to drop something.
 *
 * Asking for one byte out of a buffer of three is how small this gets: the read
 * position and the write position stand at the same place whether it is empty
 * or full, and the place is read as "full" unless the emptiness is asked about.
 */
TEST(CircleBuffer, NothingInItIsNothingToGiveUp)
{
    CircleBuffer<char>* circleBuf = new CircleBuffer<char>(3);
    ASSERT_NE(nullptr, circleBuf);

    EXPECT_TRUE(circleBuf->isEmpty());
    EXPECT_EQ(0, circleBuf->DiscardedRead(1));
    EXPECT_EQ(0, circleBuf->GetLength());
    EXPECT_TRUE(circleBuf->isEmpty());

    /**
     * What is in it after that is what comes out of it, and there is nothing.
     */
    char buf[8];
    memset(buf, 'x', sizeof(buf));
    EXPECT_EQ(0, circleBuf->Read(buf, sizeof(buf)));

    delete circleBuf;
}

/**
 * A String is put in as a whole and comes out as a whole - with the byte that
 * ends it, which is what Write(String) puts in with it.
 */
TEST(CircleBuffer, AStringComesBackAsItWentIn)
{
    CircleBuffer<char>* circleBuf = new CircleBuffer<char>(MAX_SIZE);
    ASSERT_NE(nullptr, circleBuf);

    const char* what = "1234567890abcdeABCD";
    como::String in = what;
    como::String out = "";

    EXPECT_EQ((int)in.GetByteLength() + 1, circleBuf->Write(in));
    EXPECT_EQ((int)in.GetByteLength() + 1, circleBuf->GetLength());

    EXPECT_EQ((int)in.GetByteLength() + 1, circleBuf->ReadString(out));
    EXPECT_STREQ(what, out.string());
    EXPECT_TRUE(circleBuf->isEmpty());

    delete circleBuf;
}

/**
 * Many threads write into it at once and one reads out of it, which is what it
 * is for: every thread that logs writes into it, and what the monitor reads out
 * of it is what they wrote.
 *
 * Each writer is given its own lane - the two high bits of every byte it writes
 * say which writer it came from, and the six low bits go on from where that
 * writer's last byte left off. There is room in it for everything they write,
 * so nothing of it is given up, and what has to come out is therefore exactly
 * what went in: every byte of every writer, in the order that writer wrote it,
 * and nothing twice.
 */
namespace {

const int LANES = 4;
const int HOW_MUCH_EACH_WRITES = 20000;

struct Lane
{
    std::vector<unsigned char> readOut;
};

std::vector<Lane> gLanes;
std::atomic<int> gHowMuchIsOut(0);

void WriteLane(CircleBuffer<char>* buf, int which, unsigned int seed)
{
    std::mt19937 rng(seed);
    int written = 0;

    while (written < HOW_MUCH_EACH_WRITES) {
        int count = 1 + (int)(rng() % 16u);
        if (count > HOW_MUCH_EACH_WRITES - written) {
            count = HOW_MUCH_EACH_WRITES - written;
        }

        std::vector<char> src(count);
        for (int i = 0;  i < count;  i++) {
            src[i] = (char)((which << 6) | ((written + i) & 0x3F));
        }

        /**
         * Every write is answered, and the answer is the whole of what was
         * given: there is room for all of it, so none of it is turned away.
         */
        const int n = buf->Write(src.data(), count);
        EXPECT_EQ(count, n);
        written += count;
    }
}

void DrainLanes(CircleBuffer<char>* buf)
{
    std::vector<char> got(256);
    const int everything = LANES * HOW_MUCH_EACH_WRITES;

    while (gHowMuchIsOut.load() < everything) {
        const int n = buf->Read(got.data(), (int)got.size());
        if (n > 0) {
            for (int i = 0;  i < n;  i++) {
                const unsigned char b = (unsigned char)got[i];
                const int which = (b >> 6) & 0x03;
                gLanes[which].readOut.push_back(b);
            }
            gHowMuchIsOut.fetch_add(n);
        }
    }
}

} // namespace

TEST(CircleBuffer, WhatManyThreadsWriteComesOutInTheOrderEachOfThemWroteIt)
{
    /**
     * Room for all of it, and a good deal more: nothing is given up, so what
     * comes out is what went in and the counting below can ask for all of it.
     */
    CircleBuffer<char>* circleBuf = new CircleBuffer<char>(1 << 20);
    ASSERT_NE(nullptr, circleBuf);

    gHowMuchIsOut.store(0);
    gLanes.clear();
    gLanes.resize(LANES);

    std::vector<std::thread> writers;
    for (int i = 0;  i < LANES;  i++) {
        writers.push_back(std::thread(WriteLane, circleBuf, i, 1000u + (unsigned)i));
    }
    std::thread reader(DrainLanes, circleBuf);

    for (int i = 0;  i < LANES;  i++) {
        writers[i].join();
    }
    reader.join();

    for (int i = 0;  i < LANES;  i++) {
        const std::vector<unsigned char>& out = gLanes[i].readOut;
        ASSERT_EQ(HOW_MUCH_EACH_WRITES, (int)out.size())
                    << "lane " << i << ": what came out of it is not all of"
                       " what that writer wrote into it";

        for (size_t k = 0;  k < out.size();  k++) {
            /**
             * The k-th byte this writer wrote, and no other: the six low bits
             * go round every sixty-four of them, so what the k-th has to be is
             * what k leaves when it is divided by sixty-four.
             */
            EXPECT_EQ((int)((int)k & 0x3F), (int)(out[k] & 0x3F))
                    << "lane " << i << " byte " << k
                    << ": the bytes of one writer came out of it in another"
                       " order than it wrote them";
        }
    }

    EXPECT_TRUE(circleBuf->isEmpty());
    delete circleBuf;
}

/**
 * Three of the things it is asked do not write or read anything - where the
 * reading and the writing stand, and being emptied - and for a long time they
 * were answered without taking the lock that the writing and the reading take,
 * which is to say in the middle of a write.
 *
 * What that costs: a Clear() that lands between the two halves of a Write()'s
 * `m_nWritePos += count` leaves a write position that belongs to a buffer that
 * has just been emptied. The emptiness says it holds nothing, so the writing
 * goes on from that position, and where it lands is ahead of where the reading
 * stands - so the buffer then claims a length made of a stretch of it that was
 * given up, and those bytes come out again although they have already come out.
 *
 * What is asked of it here is what a caller is entitled to ask of it while it
 * is being written into and read out of and emptied, all at once:
 *
 *   - the two places are always inside it, and it never says it holds more
 *     than it can hold;
 *   - the bytes that come out of it are never more than the bytes that went
 *     into it. A byte that went in comes out once, or not at all: what is
 *     given up to make room, and what is emptied out of it, is gone. Nothing
 *     puts a byte back.
 */
namespace {

const int HAMMERED_SIZE = 4096;

std::atomic<bool> gStop(false);
std::atomic<long> gWritten(0);
std::atomic<long> gRead(0);
std::atomic<long> gOutOfIt(0);
std::atomic<long> gBothAtOnce(0);

void HammerWrite(CircleBuffer<char>* buf, unsigned int seed)
{
    std::mt19937 rng(seed);
    long written = 0;

    while (! gStop.load()) {
        const int count = 1 + (int)(rng() % 64u);
        std::vector<char> src(count);
        for (int i = 0;  i < count;  i++) {
            src[i] = (char)(0x40 | ((written + i) & 0x3F));
        }

        const int n = buf->Write(src.data(), count);
        written += n;
    }

    gWritten.fetch_add(written);
}

void HammerRead(CircleBuffer<char>* buf)
{
    std::vector<char> got(256);
    long out = 0;

    while (! gStop.load()) {
        const int n = buf->Read(got.data(), (int)got.size());
        if (n > 0) {
            out += n;
        }
    }

    gRead.fetch_add(out);
}

/**
 * Emptied as fast as it can be asked for, which is not a thing anybody does
 * and is exactly what is needed here: the more often it is emptied, the more
 * often it is emptied in the middle of something.
 */
void HammerClear(CircleBuffer<char>* buf)
{
    while (! gStop.load()) {
        buf->Clear();
    }
}

void HammerWatch(CircleBuffer<char>* buf)
{
    while (! gStop.load()) {
        const int r = buf->GetReadPos();
        const int w = buf->GetWritePos();
        const int n = buf->GetLength();
        // Both questions of one moment: asking them one after the other is two
        // moments, and a writer or a reader may stand between them (the ring
        // is not at fault for that, but the answer is not one standing).
        bool empty = false, full = false;
        buf->GetState(empty, full);

        if ((r < 0) || (r > HAMMERED_SIZE) ||
                    (w < 0) || (w > HAMMERED_SIZE) ||
                    (n < 0) || (n > HAMMERED_SIZE)) {
            gOutOfIt.fetch_add(1);
        }

        /**
         * Nothing in it, and no room left in it, are the same standing of the
         * two positions; only one of them is true of any one moment, and both
         * of them being true of the moment this was asked about is an answer
         * taken from halfway through someone else's writing or emptying.
         */
        if (empty && full) {
            gBothAtOnce.fetch_add(1);
        }
    }
}

} // namespace

TEST(CircleBuffer, WhatIsAskedOfItWhileItIsBeingWrittenIntoAndEmptiedAtOnce)
{
    /**
     * How long it is hammered for can be said from outside
     * (CIRCLEBUFFER_HAMMER_MS), because the time a run takes is the only thing
     * that decides whether the moment is ever hit, and a run under a
     * sanitizer needs a different one from a run that is not.
     */
    const char* msText = getenv("CIRCLEBUFFER_HAMMER_MS");
    const int ms = (nullptr != msText) ? atoi(msText) : 1200;
    printf("[ CircleBuffer ] hammering it for %d ms\n", ms);

    CircleBuffer<char>* circleBuf = new CircleBuffer<char>(HAMMERED_SIZE);
    ASSERT_NE(nullptr, circleBuf);

    gStop.store(false);
    gWritten.store(0);
    gRead.store(0);
    gOutOfIt.store(0);
    gBothAtOnce.store(0);

    std::thread writer0(HammerWrite, circleBuf, 11u);
    std::thread writer1(HammerWrite, circleBuf, 22u);
    std::thread writer2(HammerWrite, circleBuf, 33u);
    std::thread reader(HammerRead, circleBuf);
    std::thread clearer(HammerClear, circleBuf);
    std::thread watcher(HammerWatch, circleBuf);

    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
    gStop.store(true);

    writer0.join();
    writer1.join();
    writer2.join();
    reader.join();
    clearer.join();
    watcher.join();

    /**
     * Whatever is still in it comes out, and is counted with the rest: what is
     * asked below is about every byte that ever came out of it, not about what
     * was left in it when the hammering stopped.
     */
    std::vector<char> got(HAMMERED_SIZE + 64);
    int n;
    while ((n = circleBuf->Read(got.data(), (int)got.size())) > 0) {
        gRead.fetch_add(n);
    }

    printf("[ CircleBuffer ] %ld byte(s) went into it, %ld came out of it\n",
                    gWritten.load(), gRead.load());

    EXPECT_EQ(0, gOutOfIt.load())
                << "a place it answered is not a place inside it";

    EXPECT_EQ(0, gBothAtOnce.load())
                << "it said it held nothing and no room was left in it, both"
                   " of one moment";

    EXPECT_LE(gRead.load(), gWritten.load())
                << "more came out of it than was put into it: bytes that had"
                   " already been given up came out again";

    EXPECT_EQ(0, circleBuf->GetLength());
    EXPECT_TRUE(circleBuf->isEmpty());

    delete circleBuf;
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
