#include <CpuCoreUtils.h>
#include <gtest/gtest.h>
#include <comosp.h>
#include <comoobj.h>
#include <comoobjapi.h>
#include <comoreflapi.h>
#include <comouuid.h>
#include <StrToX_Hashmap.h>
// after the types it is built out of: hashmap.h asks for Array and String and
// does not bring them with it
#include <hashmap.h>

#include <como/core/Math.h>
#include <como/core/RealToString.h>
#include <como/core/StringUtils.h>
#include <atomic>
#include <thread>
#include <vector>
#include <cstdio>
#include <cstring>
#include <new>
#include <unistd.h>

using namespace como;
using namespace como::core;

namespace {

/**
 * A throwaway file for nobody to remove. What is looked at below is whether a
 * shell was asked to remove it.
 */
const char* const MARKER = "/tmp/como_bughunt_util_let_alone";

void PutTheMarkerBack()
{
    FILE* marker = fopen(MARKER, "w");
    if (nullptr == marker) {
        return;
    }
    fputs("here it stands\n", marker);
    fclose(marker);
}

bool TheMarkerIsStillWhereItWasPut()
{
    FILE* marker = fopen(MARKER, "r");
    if (nullptr == marker) {
        return false;
    }
    fclose(marker);
    return true;
}

} // namespace

/**
 * What the runtime has to say about processes, it mostly reads out of /proc.
 * GetPidByNameAndUser() does not: it builds a line for `pgrep` and hands it to
 * popen(), which is to say to a shell - and it built that line with sprintf(),
 * which is told nothing about the size of what it is writing into, and answers
 * nothing about what it wanted. Two things were therefore up to whoever handed
 * the name in:
 *
 *  - how much line it needs: there were 512 bytes on that stack, and what went
 *    past them was nobody's to ask after;
 *  - and what else it says: a ';' in a name is not part of a name, it is command
 *    enough for a shell.
 */
TEST(RuntimeUtils, AProcessNameLongerThanTheLineItIsBuiltIn)
{
    char name[600];
    memset(name, 'A', sizeof(name));
    name[sizeof(name) - 1] = '\0';

    EXPECT_EQ(0, como::CpuCoreUtils::GetPidByNameAndUser(name))
              << "a name that does not fit in the line it is asked in was asked"
              << " in it anyway";

    char user[600];
    memset(user, 'B', sizeof(user));
    user[sizeof(user) - 1] = '\0';

    EXPECT_EQ(0, como::CpuCoreUtils::GetPidByNameAndUser("sleep", user))
              << "a user that does not fit in the line it is asked in was asked"
              << " in it anyway";
}

/**
 * And what goes through a shell is what a shell makes of it: it does as it is
 * asked, and a name asking for a file to be removed names no program anybody is
 * asking after.
 */
TEST(RuntimeUtils, AProcessNameThatIsACommand)
{
    PutTheMarkerBack();

    char name[256];
    snprintf(name, sizeof(name), "nosuchprocess%ld; rm -f %s",
                                                    (long)getpid(), MARKER);

    EXPECT_EQ(0, como::CpuCoreUtils::GetPidByNameAndUser(name));
    EXPECT_TRUE(TheMarkerIsStillWhereItWasPut())
              << "what stood behind the name was run: the marker it asked to"
              << " have removed is gone";

    PutTheMarkerBack();

    char user[256];
    snprintf(user, sizeof(user), "nosuchuser%ld; rm -f %s",
                                                    (long)getpid(), MARKER);

    EXPECT_EQ(0, como::CpuCoreUtils::GetPidByNameAndUser("sleep", user));
    EXPECT_TRUE(TheMarkerIsStillWhereItWasPut())
              << "what stood behind the user was run: the marker it asked to"
              << " have removed is gone";

    remove(MARKER);
}

/**
 * A name that is a name is still looked up, which is all this is for: our own
 * name out of /proc, the way pgrep will read it, comes back with the pid of a
 * program of that name behind it.
 */
TEST(RuntimeUtils, AProcessNameThatIsAName)
{
    char name[64] = {0};
    FILE* comm = fopen("/proc/self/comm", "r");
    ASSERT_NE(nullptr, comm);
    ASSERT_NE(nullptr, fgets(name, sizeof(name), comm));
    fclose(comm);

    size_t len = strlen(name);
    if ((len > 0) && ('\n' == name[len - 1])) {
        name[len - 1] = '\0';
    }
    ASSERT_NE('\0', name[0]) << "own name is not to be had out of /proc/self/comm";

    int pid = como::CpuCoreUtils::GetPidByNameAndUser(name);
    ASSERT_GT(pid, 0) << "a name that is a name was looked up and nothing was"
                      << " found: " << name;

    /**
     * And whose pid it is: a program asked after by name is what was asked
     * after, so a program of that name is what it has to be.
     */
    char itsComm[64] = {0};
    char path[64];
    snprintf(path, sizeof(path), "/proc/%d/comm", pid);
    FILE* itsCommFile = fopen(path, "r");
    ASSERT_NE(nullptr, itsCommFile) << "no process answers to pid " << pid;
    ASSERT_NE(nullptr, fgets(itsComm, sizeof(itsComm), itsCommFile));
    fclose(itsCommFile);

    size_t itsLen = strlen(itsComm);
    if ((itsLen > 0) && ('\n' == itsComm[itsLen - 1])) {
        itsComm[itsLen - 1] = '\0';
    }
    EXPECT_STREQ(name, itsComm)
              << "what answered was no program of the name asked after";
}

//=========================================================================
// HashMap: the table the runtime keeps its metadata in - a component by its
// name and by its UUID, a coclass, an interface, a constant - and a name is
// asked of it on every call made through a proxy. It had no test of its own.
//=========================================================================

/**
 * A map with nothing in it: what is asked of one is asked of nothing, and the
 * answer has to be the one that says so, and not a pointer into whatever a
 * bucket happened to be holding.
 */
TEST(RuntimeHashMap, AnEmptyMapAnswersLikeOneThatHasNothingInIt)
{
    HashMap<Integer, Integer> map;

    EXPECT_EQ(0u, map.GetDataNumber());
    EXPECT_FALSE(map.ContainsKey(0));
    EXPECT_FALSE(map.ContainsKey(1));
    EXPECT_FALSE(map.ContainsKey(-1));
    EXPECT_EQ(0, map.Get(0)) << "a key that was never put came back a value";
    EXPECT_EQ(0, map.Remove(0)) << "a key that was never put was removed";

    Array<Integer> values = map.GetValues();
    EXPECT_TRUE(values.IsNull() || (0 == values.GetLength()));

    map.Clear();    // clearing what is empty already
    EXPECT_EQ(0u, map.GetDataNumber());
}

TEST(RuntimeHashMap, WhatWasPutComesBackAndIsContained)
{
    HashMap<Integer, Integer> map;

    for (Integer i = 1;  i <= 64;  i++) {
        ASSERT_EQ(0, map.Put(i, i * 10));
    }

    EXPECT_EQ(64u, map.GetDataNumber());
    for (Integer i = 1;  i <= 64;  i++) {
        EXPECT_TRUE(map.ContainsKey(i)) << i;
        EXPECT_EQ(i * 10, map.Get(i)) << i;
    }

    EXPECT_FALSE(map.ContainsKey(65));
    EXPECT_EQ(0, map.Get(65));
}

/**
 * A key put twice is one key: the map holds what was last put under it, and
 * what it holds is one thing and not two.
 */
TEST(RuntimeHashMap, AKeyPutAgainIsTheSameKeyWithTheLastValueUnderIt)
{
    HashMap<Integer, Integer> map;

    ASSERT_EQ(0, map.Put(7, 700));
    ASSERT_EQ(0, map.Put(7, 701));
    ASSERT_EQ(0, map.Put(7, 702));

    EXPECT_EQ(1u, map.GetDataNumber());
    EXPECT_EQ(702, map.Get(7));
}

/**
 * A chain: keys whose hash lands them all in one and the same bucket. 1265 is
 * 5 * 11 * 23, so every multiple of it lands in bucket 0 of a table of five,
 * of eleven and of twenty-three buckets - and the table is grown out of the
 * first of those into the second while these are being put, which is the walk
 * along a chain that was built in one table and asked for in another.
 */
TEST(RuntimeHashMap, AChainOfKeysThatAllLandInTheSameBucket)
{
    const Integer CHAIN[4] = { 0, 1265, 2530, 3795 };

    HashMap<Integer, Integer> map(3);    // five buckets, and a chain in one

    for (Integer i = 0;  i < 4;  i++) {
        ASSERT_EQ(0, map.Put(CHAIN[i], 100 + i));
    }
    EXPECT_EQ(4u, map.GetDataNumber());
    for (Integer i = 0;  i < 4;  i++) {
        ASSERT_TRUE(map.ContainsKey(CHAIN[i])) << CHAIN[i];
        ASSERT_EQ(100 + i, map.Get(CHAIN[i])) << CHAIN[i];
    }

    // the one in the middle: it is not the head of the chain, so it is taken
    // out by the one standing before it
    EXPECT_EQ(1, map.Remove(CHAIN[1]));
    EXPECT_EQ(3u, map.GetDataNumber());
    EXPECT_FALSE(map.ContainsKey(CHAIN[1]));
    EXPECT_EQ(100 + 0, map.Get(CHAIN[0]));
    EXPECT_EQ(100 + 2, map.Get(CHAIN[2]));
    EXPECT_EQ(100 + 3, map.Get(CHAIN[3]));

    // the last of them, and then the head
    EXPECT_EQ(1, map.Remove(CHAIN[3]));
    EXPECT_EQ(1, map.Remove(CHAIN[0]));
    EXPECT_EQ(1u, map.GetDataNumber());
    EXPECT_EQ(100 + 2, map.Get(CHAIN[2]));

    // and a chain that was gone through is still one that can be added to
    ASSERT_EQ(0, map.Put(CHAIN[0], 999));
    EXPECT_EQ(999, map.Get(CHAIN[0]));
    EXPECT_EQ(100 + 2, map.Get(CHAIN[2]));
    EXPECT_EQ(2u, map.GetDataNumber());
}

/**
 * Growing: a table is made bigger whenever what it holds comes up to its
 * threshold, and everything that was in it has to be in it afterwards - a
 * rehash that lost part of what it held would lose a coclass out of the
 * component it is asked for in by name.
 */
TEST(RuntimeHashMap, GrowingKeepsEverythingThatWasPut)
{
    const Integer N = 100000;

    HashMap<Integer, Integer> map;

    for (Integer i = 0;  i < N;  i++) {
        ASSERT_EQ(0, map.Put(i, i + 1)) << i;
    }
    EXPECT_EQ((unsigned int)N, map.GetDataNumber());

    for (Integer i = 0;  i < N;  i++) {
        ASSERT_EQ(i + 1, map.Get(i)) << i;
    }

    // half of it out again: what is left is still every one of what is left
    for (Integer i = 0;  i < N;  i += 2) {
        ASSERT_EQ(1, map.Remove(i)) << i;
    }
    EXPECT_EQ((unsigned int)(N / 2), map.GetDataNumber());
    for (Integer i = 0;  i < N;  i++) {
        if ((i % 2) == 0) {
            EXPECT_FALSE(map.ContainsKey(i)) << i;
        }
        else {
            ASSERT_EQ(i + 1, map.Get(i)) << i;
        }
    }
}

/**
 * The size a map is asked to be: none at all, one, and more than the biggest
 * table the primes give - 6151 buckets is the most they say, and asking for
 * more than that is asking for a table grown out of one of them.
 */
TEST(RuntimeHashMap, TheSizeAMapIsAskedToBe)
{
    const unsigned int sizes[8] = { 0u, 1u, 2u, 5u, 50u, 6150u, 6151u, 100000u };

    for (Integer s = 0;  s < 8;  s++) {
        unsigned int size = sizes[s];
        HashMap<Integer, Integer> map(size);

        for (Integer i = 0;  i < 200;  i++) {
            ASSERT_EQ(0, map.Put(i, i + 1)) << "size " << size << ", key " << i;
        }
        EXPECT_EQ(200u, map.GetDataNumber()) << "size " << size;
        for (Integer i = 0;  i < 200;  i++) {
            ASSERT_EQ(i + 1, map.Get(i)) << "size " << size << ", key " << i;
        }
    }
}

TEST(RuntimeHashMap, EverythingThatWasPutComesBackOutOfGetValues)
{
    HashMap<Integer, Integer> map;

    for (Integer i = 0;  i < 300;  i++) {
        ASSERT_EQ(0, map.Put(i, i + 1));
    }

    Array<Integer> values = map.GetValues();
    ASSERT_FALSE(values.IsNull());
    ASSERT_EQ(300, values.GetLength());

    Long sum = 0;
    for (Integer i = 0;  i < values.GetLength();  i++) {
        sum += values[i];
    }
    // 1 + 2 + ... + 300
    EXPECT_EQ((Long)300 * 301 / 2, sum)
              << "what came back out of GetValues is not what was put in";
}

/**
 * A value found by a question of its own, and a walk that comes to every one
 * of them: what a table is for, besides being asked for one name at a time.
 */
TEST(RuntimeHashMap, AValueFoundByOneOfItsOwnAndAWalkOverAllOfThem)
{
    /**
     * The values the runtime itself keeps in one of these are components: what
     * is put under a name is a counted reference, and it is the table that
     * counts it - the same thing the boot class loader asks of the tables it
     * keeps its loaded components in.
     */
    AutoPtr<IClassLoader> loader;
    ASSERT_EQ(NOERROR, CoGetBootClassLoader(loader));
    ASSERT_TRUE(loader != nullptr);

    AutoPtr<IMetaComponent> libcore;
    ASSERT_EQ(NOERROR, loader->LoadComponent(String("libcore.so"), libcore));
    ASSERT_TRUE(libcore != nullptr);

    HashMap<String, IMetaComponent*> map;
    ASSERT_EQ(0, map.Put(String("libcore.so"), libcore));
    ASSERT_EQ(0, map.Put(String("como.demo.nothing"), nullptr));
    EXPECT_EQ(2u, map.GetDataNumber());

    IMetaComponent* wanted = libcore;
    EXPECT_EQ(wanted, map.GetValue([](void* value, void* param) -> Boolean {
                        return static_cast<IMetaComponent*>(value) ==
                                        *static_cast<IMetaComponent**>(param);
                    }, &wanted))
              << "the component that was put was not the one that came back"
              << " out of GetValue";

    IMetaComponent* nobody = reinterpret_cast<IMetaComponent*>(0x1);
    EXPECT_EQ(nullptr, map.GetValue([](void* value, void* param) -> Boolean {
                        return static_cast<IMetaComponent*>(value) ==
                                        *static_cast<IMetaComponent**>(param);
                    }, &nobody))
              << "a component that was never put came back out of GetValue";

    String walked;
    map.GetValues(walked, [](String& str, String& key, IMetaComponent*& value) {
                        str += String::Format("%s=%s;", key.string(),
                                        (nullptr == value) ? "none" : "here");
                    });

    Integer seen = 0;
    const char* p = walked.string();
    for ( ;  (nullptr != p) && ('\0' != *p);  ++p) {
        if ('=' == *p) {
            seen++;
        }
    }
    EXPECT_EQ(2, seen) << "walking the map did not come to every one of the"
                       << " two: " << walked.string();
}

TEST(RuntimeHashMap, ClearingLeavesAMapThatIsStillAMap)
{
    HashMap<Integer, Integer> map;

    for (Integer i = 0;  i < 100;  i++) {
        ASSERT_EQ(0, map.Put(i, i + 1));
    }
    map.Clear();

    EXPECT_EQ(0u, map.GetDataNumber());
    EXPECT_FALSE(map.ContainsKey(1));
    EXPECT_EQ(0, map.Get(1));
    EXPECT_EQ(0, map.Remove(1));

    ASSERT_EQ(0, map.Put(1, 42));
    EXPECT_EQ(42, map.Get(1));
    EXPECT_EQ(1u, map.GetDataNumber());
}

/**
 * The keys the runtime itself uses are names: the empty one, one letter, a
 * long one, one in UTF-8, and two that differ only at the far end.
 */
TEST(RuntimeHashMap, NamesAsKeys)
{
    HashMap<String, Integer> map;

    ASSERT_EQ(0, map.Put(String(""), 1));
    ASSERT_EQ(0, map.Put(String("a"), 2));
    ASSERT_EQ(0, map.Put(String("como::util::CMetaComponent"), 3));
    ASSERT_EQ(0, map.Put(String("\xE4\xBD\xA0\xE5\xA5\xBD"), 4));    // two CJK characters
    ASSERT_EQ(0, map.Put(String("como::util::CMetaComponen"), 5));
    ASSERT_EQ(0, map.Put(String("como::util::CMetaComponents"), 6));

    EXPECT_EQ(6u, map.GetDataNumber());
    EXPECT_EQ(1, map.Get(String("")));
    EXPECT_EQ(2, map.Get(String("a")));
    EXPECT_EQ(3, map.Get(String("como::util::CMetaComponent")));
    EXPECT_EQ(4, map.Get(String("\xE4\xBD\xA0\xE5\xA5\xBD")));
    EXPECT_EQ(5, map.Get(String("como::util::CMetaComponen")));
    EXPECT_EQ(6, map.Get(String("como::util::CMetaComponents")));
    EXPECT_FALSE(map.ContainsKey(String("como::util::CMetaComponenX")));

    char longName[4097];
    memset(longName, 'Z', sizeof(longName) - 1);
    longName[sizeof(longName) - 1] = '\0';
    String longOne(longName);
    ASSERT_EQ(0, map.Put(longOne, 7));
    EXPECT_EQ(7, map.Get(longOne));
    EXPECT_EQ(7u, map.GetDataNumber());

    EXPECT_EQ(1, map.Remove(String("")));
    EXPECT_FALSE(map.ContainsKey(String("")));
    EXPECT_EQ(6u, map.GetDataNumber());
}

//=========================================================================
// The hash of a UUID: what a table of components, coclasses, interfaces and
// class objects is indexed by.
//=========================================================================

/**
 * A UUID is built out of an int, shorts and bytes, so it is aligned on 4, and
 * the eight bytes it is hashed by stand eight bytes into it. Where a UUID does
 * not begin on an eight byte boundary - and nothing says it has to - asking
 * for those eight as a Long is asking for a long out of a misaligned address,
 * which is a thing C++ gives no answer for.
 */
TEST(RuntimeUuid, TheHashOfAUuidWhereverTheUuidStands)
{
    /**
     * Two buffers, and not one buffer with the second UUID standing four bytes
     * into it: what stands in the first is what is asked about after the second
     * was filled, and a second that overlaps the first is a first that is no
     * longer the one that was filled.
     */
    alignas(16) unsigned char buf[64];
    alignas(16) unsigned char fourIn[64];
    memset(buf, 0, sizeof(buf));
    memset(fourIn, 0, sizeof(fourIn));

    UUID* aligned = new (buf) UUID;
    UUID* notEightAligned = new (fourIn + 4) UUID;

    ASSERT_EQ(0u, (unsigned long)((const char*)aligned - (const char*)buf) % 16);
    ASSERT_NE(0u, (unsigned long)(((const char*)notEightAligned -
                                        (const char*)fourIn) + 8) % 8)
              << "this is about a UUID that is not eight-aligned, and it was"
              << " handed one that is";

    unsigned char bytes[sizeof(UUID)];
    for (size_t i = 0;  i < sizeof(bytes);  i++) {
        bytes[i] = (unsigned char)(0xA5 + i);
    }
    memcpy(aligned, bytes, sizeof(bytes));
    memcpy(notEightAligned, bytes, sizeof(bytes));

    Long want;
    memcpy(&want, bytes + 8, sizeof(want));    // mData4 and mData5

    EXPECT_EQ(want, HashUUID(*aligned));
    EXPECT_EQ(want, HashUUID(*notEightAligned))
              << "one and the same UUID, standing somewhere else, hashed"
              << " differently";
    EXPECT_EQ(HashUUID(*aligned), HashUUID(*notEightAligned));
}

/**
 * What a UUID is hashed by is the eight bytes at its end: two that are alike
 * in those and different in the eight before them hash alike, and land in one
 * bucket - a whole table of them is one chain. Whatever one thinks of that, a
 * table of such UUIDs still has to tell every one of them apart.
 */
TEST(RuntimeUuid, AUuidsThatHashAlikeAreStillToldApart)
{
    HashMap<UUID, Integer> map;

    UUID base = { 0x00000000, 0x0000, 0x0000, 0x0000,
                                        { 1, 2, 3, 4, 5, 6 } };

    const Integer N = 200;
    for (Integer i = 0;  i < N;  i++) {
        UUID id = base;
        id.mData1 = (unsigned int)i;    // the eight bytes no hash looks at
        ASSERT_EQ(0, map.Put(id, i + 1)) << i;
    }
    EXPECT_EQ((unsigned int)N, map.GetDataNumber());

    for (Integer i = 0;  i < N;  i++) {
        UUID id = base;
        id.mData1 = (unsigned int)i;
        ASSERT_TRUE(map.ContainsKey(id)) << i;
        ASSERT_EQ(i + 1, map.Get(id)) << i;
    }

    UUID never = base;
    never.mData1 = N;
    EXPECT_FALSE(map.ContainsKey(never));

    UUID other = base;
    other.mData5[5] = 7;
    EXPECT_FALSE(map.ContainsKey(other));
}

/**
 * An id built out of a name: sixteen bytes of a hash are put into the sixteen
 * bytes of a UUID, and a UUID being aligned on 4, putting them there as a
 * uint128 - which asks for 16 - was a store to a misaligned address. What is
 * asked of it here is what it has to be whatever the alignment: one name is
 * one id, every time, in all sixteen of its bytes.
 */
TEST(RuntimeUuid, AnIdMadeFromANameIsTheSameIdEveryTime)
{
    CoclassID first = CoclassIDfromName(String("como::test::Alpha"), nullptr);
    CoclassID second = CoclassIDfromName(String("como::test::Alpha"), nullptr);
    CoclassID other = CoclassIDfromName(String("como::test::Beta"), nullptr);

    EXPECT_EQ(0, memcmp(&first.mUuid, &second.mUuid, sizeof(UUID)))
              << "one name came out as two ids: what was put into the UUID is"
              << " not all sixteen bytes of it";
    EXPECT_NE(0, memcmp(&first.mUuid, &other.mUuid, sizeof(UUID)))
              << "two names came out as one id";

    UUID zero = { 0x00000000, 0x0000, 0x0000, 0x0000,
                                { 0, 0, 0, 0, 0, 0 } };
    EXPECT_NE(0, memcmp(&first.mUuid, &zero, sizeof(UUID)));

    InterfaceID iid = InterfaceIDfromName(String("como::test::IAlpha"),
                                                                nullptr);
    EXPECT_NE(0, memcmp(&iid.mUuid, &zero, sizeof(UUID)));

    ComponentID mid = ComponentIDfromName(String("como::test::alpha"), "uri");
    EXPECT_NE(0, memcmp(&mid.mUuid, &zero, sizeof(UUID)));
    EXPECT_STREQ("uri", mid.mUri);
}

//=========================================================================
// Array: what an element that is asked for and is not there comes back as.
// Asking out of bounds used to be answered by pointing at the first element,
// and an array that holds nothing has no first element and nowhere for it to
// stand - so whoever finds their way there walks into the air.
//=========================================================================

/**
 * An array that holds nothing at all: a Null one, and one asked for room for
 * nothing. Every one of these asks is out of bounds, and none of them may take
 * the process with it.
 */
TEST(RuntimeArray, AnElementAskedOfAnArrayThatHoldsNothing)
{
    Array<Integer> nothing = Array<Integer>::Null();
    Array<Integer> askedForNothing(0);

    ASSERT_TRUE(nothing.IsNull());
    EXPECT_EQ(0, askedForNothing.GetLength());

    /**
     * Reading what is not there: what comes back may not be anything of the
     * array's - an array that holds nothing has nothing of its own to hand
     * over, and pointing into it is what used to end the process.
     */
    EXPECT_EQ(&Nowhere<Integer>(), &nothing[0]);
    EXPECT_EQ(&Nowhere<Integer>(), &nothing[-1]);
    EXPECT_EQ(&Nowhere<Integer>(), &nothing[1024]);
    EXPECT_EQ(&Nowhere<Integer>(), &askedForNothing[0]);
    EXPECT_EQ(&Nowhere<Integer>(), &askedForNothing[-1]);

    const Array<Integer>& readOnly = nothing;
    EXPECT_EQ(&Nowhere<Integer>(), &readOnly[0]);
    EXPECT_EQ(&Nowhere<Integer>(), &readOnly[-1]);

    /**
     * Writing one: nobody asked for the value, and nothing of the array's is
     * what it may be written into.
     */
    nothing[0] = 42;
    nothing[-1] = 42;
    askedForNothing[0] = 42;
    askedForNothing[7] = 42;

    EXPECT_TRUE(nothing.IsNull()) << "writing out of bounds gave an array that"
                                  << " holds nothing something to hold";
    EXPECT_EQ(0, askedForNothing.GetLength());
    EXPECT_EQ(&Nowhere<Integer>(), &nothing[0]);
}

/**
 * An array that holds something, asked for elements that are not among the ones
 * it holds - past the last by one, by a long way, or from the wrong side.
 */
TEST(RuntimeArray, AnElementAskedPastTheEndOfAnArray)
{
    Array<Integer> some(8);
    for (Integer i = 0;  i < 8;  i++) {
        some[i] = i + 1;
    }

    EXPECT_EQ(1, some[0]);
    EXPECT_EQ(8, some[7]);

    /**
     * An element past the last is none of the array's: what it comes back as
     * stands outside what the array holds, and handing back its first element
     * instead - which is what this used to do - is handing back one of them.
     */
    EXPECT_EQ(&Nowhere<Integer>(), &some[8]) << "the element past the last one";
    EXPECT_NE(some.begin(), &some[8]);
    EXPECT_EQ(&Nowhere<Integer>(), &some[-1]) << "the element before the first";
    EXPECT_NE(some.begin(), &some[-1]);
    EXPECT_EQ(&Nowhere<Integer>(), &some[INT32_MAX]);
    EXPECT_EQ(&Nowhere<Integer>(), &some[INT32_MIN]);

    const Array<Integer>& readOnly = some;
    EXPECT_EQ(&Nowhere<Integer>(), &readOnly[8]);
    EXPECT_EQ(&Nowhere<Integer>(), &readOnly[-1]);

    // and what it holds is still what was put into it
    EXPECT_EQ(1, some[0]);
    EXPECT_EQ(8, some[7]);
    EXPECT_EQ(8, some.GetLength());

    /**
     * Writing past the end: nothing asks for the value, and it may not reach
     * into what stands behind the last element.
     */
    some[8] = 99;
    some[-1] = 99;
    EXPECT_EQ(8, some.GetLength());
    EXPECT_EQ(8, some[7]) << "writing past the end wrote into an element that"
                          << " is one of the array's";
}

/**
 * The same asked of an array whose elements are things of their own - a text
 * has more to it than an integer does, and what comes back has to be a text
 * that can be read and let go of.
 */
TEST(RuntimeArray, AnElementAskedPastTheEndOfAnArrayOfStrings)
{
    Array<String> nothing = Array<String>::Null();
    EXPECT_EQ(&Nowhere<String>(), &nothing[0]);
    EXPECT_EQ(&Nowhere<String>(), &nothing[-3]);

    Array<String> names(2);
    names[0] = String("one");
    names[1] = String("two");
    EXPECT_STREQ("one", names[0].string());
    EXPECT_STREQ("two", names[1].string());

    EXPECT_EQ(&Nowhere<String>(), &names[2]);
    EXPECT_EQ(&Nowhere<String>(), &names[-1]);
    EXPECT_TRUE(nothing.IsNull());
    EXPECT_STREQ("one", names[0].string());
}

TEST(RuntimeArray, AnArrayThatHoldsNothingIsStillAnArray)
{
    Array<Integer> nothing = Array<Integer>::Null();

    Integer seen = 0;
    for (Integer value : nothing) {
        seen += value;
    }
    EXPECT_EQ(0, seen);
    EXPECT_TRUE(nothing.begin() == nothing.end());

    nothing.Clear();
    EXPECT_TRUE(nothing.IsNull());

    Array<Integer> copy = nothing;
    EXPECT_TRUE(copy.IsNull());

    Array<Integer> askedForNothing(0);
    EXPECT_EQ(0, askedForNothing.GetLength());
    Integer none = 0;
    for (Integer value : askedForNothing) {
        none += value;
    }
    EXPECT_EQ(0, none);
}

/**
 * A copy told to land before the first element.
 *
 * Which element the copy begins at is a place in this array, and nothing
 * asked whether it is one. "How many are left from there" is then more than
 * how many there are - the count is the one the caller asked for - so the
 * writing begins before the first element and runs for that many. With a
 * position of -1 and a count to match the array, four are written and the
 * first of them lands outside it.
 */
TEST(RuntimeArray, ACopyAskedToLandBeforeTheFirstElementCopiesNothing)
{
    Array<Integer> dst(4);
    for (Integer i = 0;  i < 4;  i++) {
        dst[i] = i + 1;
    }
    Integer src[4] = { 10, 20, 30, 40 };

    Long copied = dst.Copy(-1, src, 4);
    EXPECT_EQ(0, copied) << "a copy that does not begin in the array copied"
                         << " some number of elements anyway";
    EXPECT_EQ(1, dst[0]) << "the first element was written from somewhere else";
    EXPECT_EQ(2, dst[1]);
    EXPECT_EQ(3, dst[2]);
    EXPECT_EQ(4, dst[3]);

    // the same asked of an array rather than of raw elements
    Array<Integer> from(2);
    from[0] = 77;
    from[1] = 88;
    EXPECT_EQ(0, dst.Copy(-1, from));
    EXPECT_EQ(1, dst[0]);
}

/**
 * A copy told to begin before the first element of what it copies FROM. What
 * is read is then read from before it - the source is a pointer, and it is
 * moved by the position before anything asks where that leaves it.
 */
TEST(RuntimeArray, ACopyAskedToBeginBeforeTheFirstElementItComesFromCopiesNothing)
{
    Array<Integer> dst(4);
    Integer src[4] = { 10, 20, 30, 40 };

    Long copied = dst.Copy(0, src, -1, 3);
    EXPECT_EQ(0, copied) << "a copy that begins before what it copies from"
                         << " copied some number of elements anyway";

    Array<Integer> from(3);
    from[0] = 5;
    from[1] = 6;
    from[2] = 7;
    EXPECT_EQ(0, dst.Copy(from, -1, 2)) << "the same, asked of an array";
}

/**
 * A copy of raw bytes asked for less than no bytes at all. That number is
 * what memcpy is handed, and as a number of bytes it is more than this
 * process has: there is no "nothing was copied" to answer afterwards.
 */
TEST(RuntimeArray, ACopyOfRawBytesAskedForLessThanNoBytesCopiesNothing)
{
    Array<Byte> dst(8);
    Byte src[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };

    EXPECT_EQ(0, dst.CopyRaw(src, -1));
    EXPECT_EQ(0, dst[0]) << "a copy that was answered as having happened";

    // and one asked for nothing to copy from, which every other Copy refuses
    EXPECT_EQ(0, dst.CopyRaw(nullptr, 8));
}

/**
 * What these are not: a copy that lands where it was told to still copies,
 * and copies that many. Kept so that refusing the positions above is not
 * achieved by refusing to copy at all.
 */
TEST(RuntimeArray, ACopyThatLandsWhereItIsToldToStillCopies)
{
    Array<Integer> dst(4);
    Integer src[2] = { 7, 8 };

    EXPECT_EQ(2, dst.Copy(1, src, 2));
    EXPECT_EQ(0, dst[0]);
    EXPECT_EQ(7, dst[1]);
    EXPECT_EQ(8, dst[2]);
    EXPECT_EQ(0, dst[3]);

    // a source position that is one of them is copied from there
    Array<Integer> from(3);
    from[0] = 1;
    from[1] = 2;
    from[2] = 3;
    Array<Integer> into(2);
    EXPECT_EQ(2, into.Copy(from, 1, 2));
    EXPECT_EQ(2, into[0]);
    EXPECT_EQ(3, into[1]);

    // raw bytes: as many as were asked for, and no more than the array holds
    Array<Byte> bytes(4);
    Byte raw[8] = { 9, 9, 9, 9, 9, 9, 9, 9 };
    EXPECT_EQ(4, bytes.CopyRaw(raw, 8));
    EXPECT_EQ(9, bytes[3]);
}

/**
 * A copy that moves a run of elements up within the array it comes from, asked
 * with that array's own pointer and a source position - the one Copy() that is
 * given its source as raw elements rather than as an Array.
 *
 * Where the two runs overlap, the direction they are copied in decides the
 * answer: with the destination above the source, walking forwards writes over
 * elements that have not been read yet. Whether the source is this array's own
 * memory is a question about the pointer that came in, not about the pointer
 * left after the source position is added to it - asked of the latter, the
 * answer is "somewhere else" for every source position above zero.
 */
TEST(RuntimeArray, ACopyThatOverlapsItsOwnSourceKeepsWhatItHasNotReadYet)
{
    Array<Integer> up(5);
    for (Integer i = 0;  i < 5;  i++) {
        up[i] = i;
    }

    /**
     * Three of them, from 1 to 2: the last one is read only after the first
     * two have been written where it stands. Walking forwards answers
     * [0 1 1 1 1] where what was there was [0 1 1 2 3].
     */
    EXPECT_EQ(3, up.Copy(2, up.GetPayload(), 1, 3));
    EXPECT_EQ(0, up[0]);
    EXPECT_EQ(1, up[1]);
    EXPECT_EQ(1, up[2]);
    EXPECT_EQ(2, up[3]);
    EXPECT_EQ(3, up[4])
              << "a copy that lands above what it copies from wrote over"
              << " elements it had not read yet";

    // The other way round, which walks forwards and was already right.
    Array<Integer> down(5);
    for (Integer i = 0;  i < 5;  i++) {
        down[i] = i;
    }
    EXPECT_EQ(3, down.Copy(0, down.GetPayload(), 2, 3));
    EXPECT_EQ(2, down[0]);
    EXPECT_EQ(3, down[1]);
    EXPECT_EQ(4, down[2]);
    EXPECT_EQ(3, down[3]);
    EXPECT_EQ(4, down[4]);

    /**
     * The same overlap asked of an Array rather than of raw elements, which
     * compares buffers and so always knew: kept here so that the two forms
     * are seen to answer the same thing.
     */
    Array<Integer> from(5);
    for (Integer i = 0;  i < 5;  i++) {
        from[i] = i;
    }
    EXPECT_EQ(3, from.Copy(2, from, 1, 3));
    EXPECT_EQ(0, from[0]);
    EXPECT_EQ(1, from[1]);
    EXPECT_EQ(1, from[2]);
    EXPECT_EQ(2, from[3]);
    EXPECT_EQ(3, from[4])
              << "the copy asked of an Array answers differently from the one"
              << " asked of its elements";
}

/**
 * Reading an element asked for by name, instead of by brackets: Get() says
 * whether there was an element there to read, which brackets cannot. Those
 * answer an index that is not one of the array's with the stand-in
 * Nowhere<T>(), so that what is read and written goes nowhere that matters -
 * and reading that stand-in afterwards tells nobody what happened.
 *
 * What Get() must not do either: write anything into what the caller pointed it
 * at when there is nothing to write, so that a caller that does not look at the
 * code it answered with is left looking at whatever it had.
 */
TEST(RuntimeArray, ReadingAnElementByNameComesWithWordAboutWhetherItWasThere)
{
    Array<Integer> some(4);
    for (Integer i = 0;  i < 4;  i++) {
        ASSERT_EQ(NOERROR, some.Set(i, i + 1));
    }

    Integer value = -1;
    EXPECT_EQ(NOERROR, some.Get(0, value));
    EXPECT_EQ(1, value);
    EXPECT_EQ(NOERROR, some.Get(3, value));
    EXPECT_EQ(4, value);

    /** Every manner of index that is not one of the four. */
    const Long notOneOfThem[] = { -1, 4, 5, 1024, INT32_MIN, INT32_MAX };
    for (Long index : notOneOfThem) {
        value = -1;
        EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, some.Get(index, value))
                << "asked for index " << index;
        EXPECT_EQ(-1, value)
                << "index " << index << " was refused, and what the caller had"
                << " was written over all the same";
    }

    /** Get() asks the array nothing about changing it: there is a const one. */
    const Array<Integer>& readOnly = some;
    value = -1;
    EXPECT_EQ(NOERROR, readOnly.Get(2, value));
    EXPECT_EQ(3, value);
    value = -1;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, readOnly.Get(4, value));
    EXPECT_EQ(-1, value);

    /**
     * An array that holds nothing has no elements, so every index asked of it
     * is refused: one it was never given room for, and one asked for room for
     * none.
     */
    Array<Integer> nothing = Array<Integer>::Null();
    Array<Integer> askedForNothing(0);
    value = -1;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, nothing.Get(0, value));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, nothing.Get(-1, value));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, askedForNothing.Get(0, value));
    EXPECT_EQ(-1, value);

    /** Reading changed nothing about the four it holds. */
    EXPECT_EQ(4, some.GetLength());
    for (Integer i = 0;  i < 4;  i++) {
        EXPECT_EQ(i + 1, some[i]);
    }
}

/**
 * Writing an element by name, and the word about whether there was an element
 * for it to go into. Set() used to say nothing at all and write to nobody: an
 * index past the end was named in a log line and dropped on the floor, which is
 * how a caller came to believe it had filled an element that was never there.
 */
TEST(RuntimeArray, WritingAnElementByNameComesWithWordAboutWhetherThereWasOne)
{
    Array<Integer> some(4);
    for (Integer i = 0;  i < 4;  i++) {
        EXPECT_EQ(NOERROR, some.Set(i, i + 1));
    }

    const Long notOneOfThem[] = { -1, 4, 5, 1024, INT32_MIN, INT32_MAX };
    for (Long index : notOneOfThem) {
        EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, some.Set(index, 99))
                << "asked to write index " << index;
    }

    /** Refused writes leave no trace: four elements, the same four values. */
    EXPECT_EQ(4, some.GetLength());
    for (Integer i = 0;  i < 4;  i++) {
        EXPECT_EQ(i + 1, some[i]) << "element " << i;
    }

    /** Nor do they lengthen an array: Set() never makes room. */
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, some.Set(4, 99));
    EXPECT_EQ(4, some.GetLength());

    /**
     * An array that holds nothing: no index of it is one to write into, and
     * being refused one leaves it holding nothing rather than holding one.
     */
    Array<Integer> nothing = Array<Integer>::Null();
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, nothing.Set(0, 42));
    EXPECT_TRUE(nothing.IsNull())
            << "a write that was refused gave an array that holds nothing"
            << " something to hold";

    Array<Integer> askedForNothing(0);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, askedForNothing.Set(0, 42));
    EXPECT_EQ(0, askedForNothing.GetLength());
}

/**
 * The same two, asked of an array whose elements are things of their own: a
 * text is not an integer, and what is read out and written in has to hold
 * together afterwards - including what was read out before into the caller's
 * own text, which a refusal may not quietly replace.
 */
TEST(RuntimeArray, ReadingAndWritingByNameAnArrayOfThingsOfTheirOwn)
{
    Array<String> names(2);
    ASSERT_EQ(NOERROR, names.Set(0, String("one")));
    ASSERT_EQ(NOERROR, names.Set(1, String("two")));

    String read;
    ASSERT_EQ(NOERROR, names.Get(0, read));
    EXPECT_STREQ("one", read.string());
    ASSERT_EQ(NOERROR, names.Get(1, read));
    EXPECT_STREQ("two", read.string());

    read = String("what the caller had");
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, names.Get(2, read));
    EXPECT_STREQ("what the caller had", read.string());
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, names.Get(-1, read));
    EXPECT_STREQ("what the caller had", read.string());

    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, names.Set(2, String("three")));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, names.Set(-5, String("three")));

    EXPECT_EQ(2, names.GetLength());
    EXPECT_STREQ("one", names[0].string());
    EXPECT_STREQ("two", names[1].string());
}

/**
 * An array moved into itself - `some = std::move(some)`.
 *
 * A move lets go of what it holds and takes what is being moved from, and here
 * those are the same array: the release comes first, then the buffer pointer is
 * taken back from the very place it was let go of, and the line that empties
 * what was moved from empties this one too. What was left was an array holding
 * nothing and saying nothing about it - IsNull() true and a length of 0, while
 * whatever shared its buffer went on sharing whatever stands there now. A move
 * into itself has to leave the array it was asked of standing.
 */
TEST(RuntimeArray, AnArrayMovedIntoItselfStillHoldsWhatItHeld)
{
    Array<Integer> some(4);
    for (Integer i = 0;  i < 4;  i++) {
        some[i] = i + 1;
    }

    /**
     * Written out like this it looks like something nobody would write, and it
     * mostly is not written: what writes it is a template, or a macro, or a
     * helper that takes whatever it was given and hands it on - and there the
     * name it moves from is another name for this one.
     */
    some = std::move(some);

    EXPECT_FALSE(some.IsNull())
            << "an array moved into itself was left holding nothing";
    EXPECT_EQ(4, some.GetLength());
    for (Integer i = 0;  i < 4;  i++) {
        EXPECT_EQ(i + 1, some[i]) << "element " << i;
    }

    /**
     * And again with somebody else sharing the buffer: neither of them may
     * come out of it lighter than they went in.
     */
    Array<Integer> sharing = some;
    EXPECT_EQ(4, sharing.GetLength());

    some = std::move(some);

    EXPECT_EQ(4, some.GetLength());
    EXPECT_EQ(1, some[0]);
    EXPECT_EQ(4, some[3]);
    EXPECT_EQ(4, sharing.GetLength());
    EXPECT_EQ(4, sharing[3]);

    /**
     * The same with elements that are destroyed when the buffer goes: had the
     * move let go of them, the two texts standing here would answer nobody.
     */
    Array<String> names(2);
    names[0] = String("one");
    names[1] = String("two");

    names = std::move(names);

    EXPECT_FALSE(names.IsNull());
    EXPECT_EQ(2, names.GetLength());
    EXPECT_STREQ("one", names[0].string());
    EXPECT_STREQ("two", names[1].string());
}

/**
 * Printing a double and reading it again must give the double it was printed
 * from: that is what every caller of DoubleToString is asking for, whether it
 * is a log line or a number handed to another process. The big-integer
 * generator behind the large and the very small used to stop one digit early
 * now and then, so the string it handed out named the neighbouring double.
 * These are four numbers caught doing exactly that.
 */
TEST(RuntimeRealToString, ReadingBackWhatWasPrintedGivesTheSameDouble)
{
    /** The bits are written unsigned: half of them do not fit in a Long. */
    const unsigned long long kBits[] = {
        0xc3971e2662b6956bULL, 0xc3cefaab825db5fdULL,
        0x439590382b948485ULL, 0x4394bfba7cfef467ULL
    };

    for (unsigned long long bits : kBits) {
        Double d = Math::LongBitsToDouble((Long)bits);
        String printed = RealToString::DoubleToString(d);
        Double readBack = 0.0;
        ASSERT_EQ(NOERROR, StringUtils::ParseDouble(printed, readBack)) << printed.string();
        EXPECT_EQ((Long)bits, Math::DoubleToLongBits(readBack)) << printed.string();
    }
}

/**
 * The digits the generator makes along the way used to be kept for everybody:
 * eight threads printing eight different numbers each got whichever digits
 * another one happened to have put there last, which is most of the answers
 * wrong - a number printed by these is read by whoever asked for it, so they
 * have to belong to the caller making it.
 */
TEST(RuntimeRealToString, ThreadsPrintingAtTheSameTimeEachPrintTheirOwnNumber)
{
    const int kThreads = 8;
    std::vector<Double> numbers;
    std::vector<String> expected;
    for (int i = 0;  i < kThreads;  i++) {
        /** Half of them take the slow (big-integer) path, half the fast one. */
        numbers.push_back((0 == i % 2) ? 0.1 * (i + 1) + 1e-17 * (i + 1)
                                       : 1234567890123456.0 + i);
        expected.push_back(RealToString::DoubleToString(numbers[i]));
    }

    std::atomic<int> wrong { 0 };
    std::vector<std::thread> threads;
    const int kRounds = 20000;
    for (int i = 0;  i < kThreads;  i++) {
        threads.emplace_back([&expected, &numbers, &wrong, i]() {
            for (int n = 0;  n < kRounds;  n++) {
                String printed = RealToString::DoubleToString(numbers[i]);
                if (0 != strcmp(printed.string(), expected[i].string())) {
                    if (wrong.fetch_add(1) < 3) {
                        printf("    thread %d printed \"%s\" where \"%s\" was asked for\n",
                                                i, printed.string(), expected[i].string());
                    }
                }
            }
        });
    }
    for (std::thread& thread : threads) {
        thread.join();
    }

    EXPECT_EQ(0, wrong.load()) << "out of " << kThreads * kRounds << " printings";
}

/**
 * StrToX_Hashmap keeps a key by copying it into a node it takes off the high end
 * of a heap the caller hands it, and a key is read afterwards by strcmp and by
 * the strlen that puts the value just past it - so a key has to end somewhere.
 * The std::string half of it used to ask for room for the characters and for the
 * padding only, and to copy the characters only: a key whose length is a
 * multiple of sizeof(void *) is given no padding, so its last character stood
 * flush against the end of what was asked for, and what the readers went on
 * into was what stands behind the heap.
 */
TEST(RuntimeStrToXHashmap, AKeyIsGivenRoomForTheCharacterThatEndsIt)
{
    char* heap = new char[4096];
    StrToX_Hashmap map(heap, 4096);

    // 8: no padding is left over after it
    std::string key("12345678");
    char* put = nullptr;
    char** where = map.vHashmap_stdstring(&key, &put, false);
    ASSERT_NE(nullptr, where) << "the key was not taken";

    /**
     * What the value is written through is where the key ends. Writing there and
     * asking for the key again says whether the place that was handed out is the
     * place the key's own end makes, without this test having to know how wide a
     * node is.
     */
    const char* const written = "VALUE!";
    memcpy(*where, written, strlen(written) + 1);

    char* got = nullptr;
    char** again = map.vHashmap_stdstring(&key, &got, true);
    ASSERT_NE(nullptr, again) << "the key that was put in is not found";
    EXPECT_STREQ(written, *again)
            << "what was written through the place given for the value is not"
               " what came back: the value was put where the key does not end";

    delete[] heap;
}

/**
 * MakeKey_X is what makes a key that is more than a name: the name, then a
 * '\0', then the bytes of a value. Two such keys of one name and of different
 * values are two keys, and strcmp cannot tell them apart - it stops at the
 * '\0', so what it compared was the name against the name, and the second one
 * was answered with the first one's entry.
 */
TEST(RuntimeStrToXHashmap, TwoKeysOfOneNameAndOfDifferentValuesAreTwoKeys)
{
    char* heap = new char[4096];
    StrToX_Hashmap map(heap, 4096);

    std::string one = StrToX_Hashmap::MakeKey_X((char*)"svc", (Integer)1);
    std::string two = StrToX_Hashmap::MakeKey_X((char*)"svc", (Integer)2);
    ASSERT_NE(one.size(), 0u);
    ASSERT_EQ(one.size(), two.size());

    char* v1 = nullptr;
    char* v2 = nullptr;
    char** p1 = map.vHashmap_stdstring(&one, &v1, false);
    char** p2 = map.vHashmap_stdstring(&two, &v2, false);
    ASSERT_NE(nullptr, p1);
    ASSERT_NE(nullptr, p2);

    // each question needs a char* of its own: what comes back is the place the
    // caller's char* was filled with, so asking twice with one loses the first
    char* q1 = nullptr;
    char* q2 = nullptr;
    char** f1 = map.vHashmap_stdstring(&one, &q1, true);
    char** f2 = map.vHashmap_stdstring(&two, &q2, true);
    ASSERT_NE(nullptr, f1);
    ASSERT_NE(nullptr, f2);

    EXPECT_NE(*p1, *p2) << "two keys that differ in the value were given one"
                           " entry between them";
    EXPECT_EQ(*p1, *f1) << "asking for the first answered with the second";
    EXPECT_EQ(*p2, *f2) << "asking for the second answered with the first";

    delete[] heap;
}

/**
 * What a unit of a CMemPool takes is worked out from what it is asked for: the
 * header is added to it and that is rounded up, near the top of size_t the
 * addition wraps - SIZE_MAX comes out as a stride of sizeof(_Unit) and no more,
 * so a pool built for it stands on a block of a few hundred bytes while
 * m_ulUnitSize still says it can give out anything at all. Alloc asks only
 * whether what was wanted is more than that, so it hands out one of those
 * units for whatever was asked for, and what the caller writes past it stands
 * outside the block.
 */
TEST(RuntimeMemPool, ASizeNoUnitCanBeMadeOfIsNoPool)
{
    const size_t tooWide = (size_t)-1;

    // a stride that cannot be stood for says so
    EXPECT_EQ((size_t)0, CMemPool::GetUnitStride(tooWide));

    // and so does a block that wrapped, however it was wrapped
    EXPECT_EQ((size_t)0, CMemPool::GetBlockSize(10, tooWide));
    EXPECT_EQ((size_t)0, CMemPool::GetBlockSize(tooWide / 8, 64));

    CMemPool pool(nullptr, 10, tooWide);

    /**
     * What is asked of a pool that was never built: no unit of its own, which
     * for MUST_USE_MEM_POOL is no memory at all - and not a piece of a block
     * that is too small for what was asked for. (SetBuffer is protected, so the
     * pool that does not exist is asked for a unit instead of being asked
     * whether it stands.)
     */
    EXPECT_EQ(nullptr, pool.Alloc(1000, MUST_USE_MEM_POOL));
    EXPECT_EQ(nullptr, pool.Alloc(0, MUST_USE_MEM_POOL));
}

/**
 * The other half of it: sizes that do stand up are still a pool, and what is
 * given out is wide enough for what was asked for - so the guard above cannot
 * be one that refuses everything.
 */
TEST(RuntimeMemPool, AUnitGivenOutIsWideEnoughForWhatWasAskedOfIt)
{
    const size_t unitSize = 64;
    CMemPool pool(nullptr, 16, unitSize);

    void* p = pool.Alloc(unitSize, MUST_USE_MEM_POOL);
    ASSERT_NE(nullptr, p) << "a pool of sixteen units of 64 has none to give";

    memset(p, 0xC3, unitSize);         // every byte asked for is a byte given

    // more than a unit holds is not answered out of the pool
    EXPECT_EQ(nullptr, pool.Alloc(unitSize + 1, MUST_USE_MEM_POOL));

    pool.Free(p);
}

/**
 * What an assignment of a pointer to the very object it already holds does.
 *
 * AutoPtr's own operators for T* and AutoPtr<T> answer `mPtr == other' before
 * they do anything; the ones for a type that has to be probed first
 * (MoveAssignImpl) used to give the held reference back before taking the new
 * one. Whoever was holding the last reference was therefore letting go of the
 * object in the middle of the assignment, and the taking that followed - and
 * everything after it - landed on a pointer that was already gone. Holding the
 * same object through two of its interfaces and giving one to the other is how
 * that is asked for, and it is not a mistake anybody would notice making.
 */
TEST(RuntimeAutoPtr, AnObjectHandedToItselfIsStillHeldAfterwards)
{
    AutoPtr<IMetaComponent> mc;
    ASSERT_EQ(NOERROR, CoGetComponentMetadataWithPath(String("libcore.so"),
                                                            nullptr, mc))
            << "no metadata, nothing to hold";
    ASSERT_TRUE(nullptr != mc.Get());

    // The component's metadata is itself a COMO object, so it is two
    // interfaces over one and the same object that are held here.
    IMetaComponent* raw = mc;           // the same object, no reference taken
    AutoPtr<IInterface> held = mc;      // the same object, held through another
                                        // of its interfaces
    mc = nullptr;                       // this one lets go: `held' is the last

    held = raw;                         // the object, given to itself

    // Before: the object was destroyed here, by the Release that came first,
    // and both this call and the AddRef before it fall on freed memory.
    InterfaceID iid;
    EXPECT_EQ(NOERROR, held->GetInterfaceID(held, iid));
    EXPECT_TRUE(nullptr != held.Get());
}

/**
 * The same thing asked by moving: `held = std::move(held)'. Emptying the
 * right-hand side empties the left one with it, so the reference held must be
 * left alone - it is the only one, and the destructor gives it back once.
 */
TEST(RuntimeAutoPtr, AnObjectMovedToItselfIsStillHeldAfterwards)
{
    AutoPtr<IMetaComponent> mc;
    ASSERT_EQ(NOERROR, CoGetComponentMetadataWithPath(String("libcore.so"),
                                                            nullptr, mc))
            << "no metadata, nothing to hold";
    ASSERT_TRUE(nullptr != mc.Get());

    AutoPtr<IInterface> held = mc;
    mc = nullptr;                       // `held' is the last one holding it

    held = std::move(held);             // moved to itself

    EXPECT_TRUE(nullptr != held.Get())
            << "a move to itself left nothing behind";
    InterfaceID iid;
    EXPECT_EQ(NOERROR, held->GetInterfaceID(held, iid));
}

//---- What an array is while it is being given another one ---------------------
//
// A como::Array is a handle: a pointer to a buffer and the number of elements
// in it. Handing one over is two writes (`mData`, then `mSize`), and copying
// one is two reads followed by a reference taken on what was read. Two threads
// doing those at once on one handle can therefore see a pointer from one buffer
// beside a length from another - and can take the reference after the buffer
// has been let go of.
//
// This is not a race a caller is meant to have: whoever shares a handle between
// threads is expected to guard it, and that is now written in Array's own
// comment. It cannot run with the suite: it spoils the heap by design
// (measured on the release tree: "malloc(): unaligned tcache chunk detected").
// It is kept, marked not to run, as the record of what happens when the rule is
// broken - and as the reason ConcurrentHashMap keeps its table behind a
// sequence count instead of sharing the handle.

TEST(RuntimeArrayAtOnce, DISABLED_WhatIsReadWhileItIsGivenAnotherIsWhole)
{
    const Integer LENGTH = 64;
    const Integer ROUNDS = 20000;

    Array<Char> shared(LENGTH);
    ASSERT_FALSE(shared.IsNull());
    for (Integer k = 0; k < LENGTH; k++) {
        Char one = (Char)('a' + (k % 26));
        shared.Set(k, one);
    }

    std::atomic<Boolean> theGivingIsOver(false);
    std::atomic<Integer> notWhole(0);

    std::thread giver([&]() {
        for (Integer i = 0; i < ROUNDS; i++) {
            Array<Char> fresh(LENGTH);
            for (Integer k = 0; k < LENGTH; k++) {
                Char one = (Char)('a' + ((i + k) % 26));
                fresh.Set(k, one);
            }
            shared = fresh;
        }
        theGivingIsOver.store(true);
    });

    std::vector<std::thread> readers;
    for (Integer t = 0; t < 4; t++) {
        readers.emplace_back([&]() {
            while (!theGivingIsOver.load()) {
                Array<Char> copy = shared;
                Integer length = copy.GetLength();
                if (length < 0 || length > LENGTH) {
                    notWhole.fetch_add(1);
                    continue;
                }
                for (Integer k = 0; k < length; k++) {
                    Char one = 0;
                    if (copy.Get(k, one) != NOERROR) {
                        notWhole.fetch_add(1);
                        break;
                    }
                    if (one < 'a' || one > 'z') {
                        notWhole.fetch_add(1);
                        break;
                    }
                }
            }
        });
    }

    giver.join();
    for (size_t i = 0; i < readers.size(); i++) {
        readers[i].join();
    }

    EXPECT_EQ(0, notWhole.load()) << "a copy taken while another was being given"
            << " was not the array it said it was";
}

//-------------------------------------------------------------------------
// The weak reference of an object: what it resolves to, and what happens to
// it when the last strong reference goes while other threads are resolving.
// A plain Object is enough: what is asked is the reference, not the object.
//-------------------------------------------------------------------------

TEST(WeakReference, WhatIsResolvedKeepsWhatItIsOfAlive)
{
    AutoPtr<IObject> subject = new Object();
    ASSERT_NE(nullptr, subject.Get());
    AutoPtr<IWeakReference> weak = Object::GetWeakReference(subject.Get());
    ASSERT_NE(nullptr, weak.Get());

    IInterface* resolved = nullptr;
    ASSERT_EQ(NOERROR, weak->Resolve(IID_IObject, &resolved));
    ASSERT_NE(nullptr, resolved);
    AutoPtr<IObject> held = IObject::Probe(resolved);
    resolved->Release();
    ASSERT_NE(nullptr, held.Get());

    /* The only strong reference the test had is let go of: what was resolved
       is a reference of its own and keeps the object alive. */
    subject = nullptr;

    Long hash = 0;
    ASSERT_EQ(NOERROR, held->GetHashCode(hash));
    EXPECT_NE((Long)0, hash);

    IInterface* again = nullptr;
    ASSERT_EQ(NOERROR, weak->Resolve(IID_IObject, &again));
    ASSERT_NE(nullptr, again) << "an object that is still held was not resolved";
    again->Release();

    held = nullptr;

    /* What the last strong reference held is gone now, however often it is
       asked for. */
    IInterface* gone = reinterpret_cast<IInterface*>(0x1);
    ASSERT_EQ(NOERROR, weak->Resolve(IID_IObject, &gone));
    EXPECT_EQ(nullptr, gone);

    gone = reinterpret_cast<IInterface*>(0x1);
    ASSERT_EQ(NOERROR, weak->Resolve(IID_IObject, &gone));
    EXPECT_EQ(nullptr, gone) << "an object that has gone was resolved again";
}

TEST(WeakReference, AnObjectThatHasGoneIsNotResolved)
{
    AutoPtr<IWeakReference> weak;
    {
        AutoPtr<IObject> subject = new Object();
        weak = Object::GetWeakReference(subject.Get());
        ASSERT_NE(nullptr, weak.Get());
    }

    for (Integer i = 0;  i < 100;  i++) {
        IInterface* one = reinterpret_cast<IInterface*>(0x1);
        ASSERT_EQ(NOERROR, weak->Resolve(IID_IObject, &one));
        ASSERT_EQ(nullptr, one) << "ask " << i;
    }
}

/**
 * Four threads resolving the same weak reference while the one strong
 * reference there is goes away. What is resolved is either nothing or an
 * object that answers for itself: an object on its way out that can still be
 * resolved is a use-after-free waiting to happen.
 */
TEST(WeakReference, WhatIsResolvedWhileItGoesAwayIsWholeOrNothing)
{
    const Integer ROUNDS = 50;

    for (Integer round = 0;  round < ROUNDS;  round++) {
        AutoPtr<IObject> subject = new Object();
        AutoPtr<IWeakReference> weak = Object::GetWeakReference(subject.Get());
        ASSERT_NE(nullptr, weak.Get());

        std::atomic<bool> stop(false);
        std::atomic<Integer> wrong(0);
        std::atomic<Long> taken(0);
        std::vector<std::thread> threads;
        for (Integer t = 0;  t < 4;  t++) {
            threads.emplace_back([&weak, &stop, &wrong, &taken]() {
                while (!stop.load(std::memory_order_relaxed)) {
                    IInterface* one = nullptr;
                    if (FAILED(weak->Resolve(IID_IObject, &one))) {
                        wrong.fetch_add(1);
                        continue;
                    }
                    if (nullptr == one) {
                        continue;
                    }
                    /* A reference of its own, which is given back below. */
                    AutoPtr<IObject> held = IObject::Probe(one);
                    one->Release();
                    Long hash = 0;
                    if ((nullptr == held.Get()) || FAILED(held->GetHashCode(hash))) {
                        wrong.fetch_add(1);
                    }
                    taken.fetch_add(1);
                }
            });
        }

        usleep(2000);
        subject = nullptr;
        usleep(2000);
        stop = true;
        for (size_t i = 0;  i < threads.size();  i++) {
            threads[i].join();
        }

        EXPECT_EQ(0, wrong.load()) << "round " << round;
        EXPECT_GT(taken.load(), (Long)0) << "round " << round
                << ": nothing was resolved while the object was there";

        IInterface* after = reinterpret_cast<IInterface*>(0x1);
        ASSERT_EQ(NOERROR, weak->Resolve(IID_IObject, &after));
        EXPECT_EQ(nullptr, after) << "round " << round;
    }
}

/**
 * An object that says its life is extended to its weak references: it is not
 * destroyed when the last strong reference goes, and can be taken up again
 * from a weak one.
 */
class AliveWhileWeakened
    : public Object
{
public:
    AliveWhileWeakened()
    {
        ExtendObjectLifetime(OBJECT_LIFETIME_WEAK);
    }
};

TEST(WeakReference, AnObjectWhoseLifeIsExtendedToWeakIsTakenUpAgain)
{
    AliveWhileWeakened* raw = new AliveWhileWeakened();
    AutoPtr<IObject> subject = raw;
    AutoPtr<IWeakReference> weak = Object::GetWeakReference(subject.Get());
    ASSERT_NE(nullptr, weak.Get());

    /* The last strong reference the test holds goes; the object stays, which
       is what it asked for. */
    subject = nullptr;

    IInterface* one = nullptr;
    ASSERT_EQ(NOERROR, weak->Resolve(IID_IObject, &one));
    ASSERT_NE(nullptr, one) << "an object whose life is extended to weak was"
            << " not taken up again after its last strong reference";
    AutoPtr<IObject> held = IObject::Probe(one);
    one->Release();
    ASSERT_NE(nullptr, held.Get());

    Long hash = 0;
    EXPECT_EQ(NOERROR, held->GetHashCode(hash));
    held = nullptr;

    /* The weak reference is the last of them: letting go of it is what takes
       the object away, and nothing is left to ask afterwards. */
    weak = nullptr;
}

/**
 * A weak reference asked for an interface the object does not have: what is
 * taken up while the question is asked is given back before the answer, so
 * that asking for the wrong one neither keeps the object alive nor takes it
 * away. The object is asked for something it does have afterwards, and has to
 * be there.
 */
TEST(WeakReference, AskingForAnInterfaceItDoesNotHaveNeitherKeepsNorTakesIt)
{
    AutoPtr<IObject> subject = new Object();
    AutoPtr<IWeakReference> weak = Object::GetWeakReference(subject.Get());
    ASSERT_NE(nullptr, weak.Get());

    for (Integer i = 0;  i < 1000;  i++) {
        IInterface* notThere = reinterpret_cast<IInterface*>(0x1);
        ASSERT_EQ(NOERROR, weak->Resolve(IID_IWeakReference, &notThere));
        ASSERT_EQ(nullptr, notThere) << "ask " << i;
    }

    IInterface* there = nullptr;
    ASSERT_EQ(NOERROR, weak->Resolve(IID_IObject, &there));
    ASSERT_NE(nullptr, there) << "the object was taken away by a question it"
            << " could not answer";
    there->Release();

    /* And it still goes when the last strong reference does. */
    subject = nullptr;

    IInterface* gone = reinterpret_cast<IInterface*>(0x1);
    ASSERT_EQ(NOERROR, weak->Resolve(IID_IObject, &gone));
    EXPECT_EQ(nullptr, gone);
}
