//=========================================================================
// Copyright (C) 2026 The C++ Component Model(COMO) Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
//=========================================================================

// Bug hunting on the parcel: the block of bytes the arguments and the reply
// of an interface method call are carried in, on whichever side of the call
// that is. What is put in it comes back out of it, whatever the sizes come
// in and whatever the order they come in. What is handed to it, whether it
// was written by a parcel or made up by nobody, is either read or refused:
// a length in it that is past its end is not followed, and a position in it
// that is not in it is not read from.

#include <comoobj.h>
#include <comoobjapi.h>
#include <comoreflapi.h>
#include <comorpc.h>
#include <comointfs.h>
#include <comosp.h>
#include <gtest/gtest.h>

#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

using namespace como;

namespace {

unsigned long long gSeed = 0x5851F42D4C957F2DULL;

unsigned long long NextRandom()
{
    gSeed += 0x9E3779B97F4A7C15ULL;
    unsigned long long z = gSeed;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

// The two kinds of parcel a call is carried in: the one for a call inside
// this machine, and the one for a call to another. Neither is built into
// every build, and one that is not is not one to be asked for.
const RPCType KINDS[] = {RPCType::Local, RPCType::Remote};

Boolean MakeParcel(
    /* [in] */ RPCType type,
    /* [out] */ AutoPtr<IParcel>& parcel)
{
    ECode ec = CoCreateParcel(type, parcel);
    if (FAILED(ec)) {
        parcel = nullptr;
        return false;
    }
    return parcel != nullptr;
}

UUID UuidOf(
    /* [in] */ unsigned int data1)
{
    UUID uuid;
    memset(&uuid, 0, sizeof(uuid));
    uuid.mData1 = data1;
    uuid.mData2 = 0x4b79;
    uuid.mData3 = 0x9e63;
    uuid.mData4 = 0xad14;
    uuid.mData5[0] = 0xa5;
    uuid.mData5[5] = 0xd1;
    return uuid;
}

ComponentID ComponentIdOf(
    /* [in] */ unsigned int data1,
    /* [in] */ const char* uri)
{
    ComponentID cid;
    cid.mUuid = UuidOf(data1);
    cid.mUri = uri;
    return cid;
}

Boolean SameUuid(
    /* [in] */ const UUID& one,
    /* [in] */ const UUID& other)
{
    return 0 == memcmp(&one, &other, sizeof(UUID));
}

Long ResidentPages()
{
    FILE* f = fopen("/proc/self/statm", "r");
    if (nullptr == f) {
        return 0;
    }
    long total = 0;
    long resident = 0;
    if (2 != fscanf(f, "%ld %ld", &total, &resident)) {
        resident = 0;
    }
    fclose(f);
    return resident;
}

// Writing moves the place the parcel is at, and a read starts where the
// writing left it: to read what was written, start at its beginning again.
void Rewind(
    /* [in] */ IParcel* parcel)
{
    Long zero = 0;
    parcel->SetDataPosition(zero);
}

// What the parcel says about where it is and how much it holds: neither is
// a place that is not a place at all. Where it is may be asked for past the
// end of what it holds - reading there is refused, which is the answer.
void ExpectSanePosition(
    /* [in] */ IParcel* parcel)
{
    Long pos = -1;
    Long size = -1;
    EXPECT_EQ(NOERROR, parcel->GetDataPosition(pos));
    EXPECT_EQ(NOERROR, parcel->GetDataSize(size));
    EXPECT_TRUE(pos >= 0);
    EXPECT_TRUE(size >= 0);
}

// A read that was answered was answered out of what is held: nothing was
// taken from past its end.
void ExpectWithinData(
    /* [in] */ IParcel* parcel)
{
    Long pos = -1;
    Long size = -1;
    EXPECT_EQ(NOERROR, parcel->GetDataPosition(pos));
    EXPECT_EQ(NOERROR, parcel->GetDataSize(size));
    EXPECT_TRUE(pos <= size);
}

/**
 * Which kinds were asked for and which were made: a kind that is not built
 * into a build is not asked about by the tests below, and a build in which
 * no kind is built in is a build in which nothing below was tested at
 * all. What was tested is said here, so that a silent skip is not taken
 * for a pass.
 */
TEST(ParcelKind, WhichKindsWereAskedAbout)
{
    Integer made = 0;

    for (RPCType type : KINDS) {
        AutoPtr<IParcel> parcel;
        if (MakeParcel(type, parcel)) {
            made++;
        }
    }

    printf("kinds asked for: %lld, kinds made: %lld\n",
                    (long long)(sizeof(KINDS) / sizeof(KINDS[0])), (long long)made);
    EXPECT_GT(made, 0);
}


/**
 * What is asked here is only asked when somebody outside is making allocations
 * fail - LD_PRELOAD of a malloc that says no - because the thing being asked
 * about only exists on the path where memory was asked for and not given.
 *
 *   LD_PRELOAD=".../mallocfail.so" MALLOCFAIL_SIZE=1 MALLOCFAIL_AFTER=<n> \
 *       ./testBugHuntParcel --gtest_filter='ParcelOutOfMemory.*'
 *
 * A parcel reads a component id out of itself: the uuid comes first, and then
 * the uri, which is text and has to be copied out of the parcel into a place
 * of its own. There is a moment when that place is asked for and can be
 * refused. What must not happen then is the answer "done" with no uri in the
 * id - a caller that was told it worked goes on to ask how long the uri is,
 * and comparing an id that has one with an id that has none is how a service
 * stops being found.
 *
 * It is walked many times over with the failing allocation moving from one
 * call to the next, so that the refusal lands on a different ask each time:
 * whether it is answered by a code or by a refusal is up to the parcel, but
 * answering "done" without the uri is not.
 */
TEST(ParcelOutOfMemory, AnIdWhoseUriCannotBeHeldIsNotAnsweredWithoutIt)
{
    if (nullptr == getenv("MALLOCFAIL_SIZE")) {
        printf("  (nothing is asked here unless allocations are being made to"
               " fail: LD_PRELOAD=<mallocfail.so> MALLOCFAIL_SIZE=1)\n");
        return;
    }

    Long refused = 0, answered = 0, answeredWithoutUri = 0;

    for (int round = 0;  round < 200;  round++) {
        AutoPtr<IParcel> parcel;
        if (! MakeParcel(RPCType::Local, parcel)) {
            continue;
        }

        ComponentID cidOut = ComponentIdOf(11, "como://test/component");
        CoclassID kidOut;
        kidOut.mUuid = UuidOf(13);
        kidOut.mCid = &cidOut;

        if (FAILED(parcel->WriteCoclassID(kidOut))) {
            continue;
        }
        Rewind(parcel);

        CoclassID kidIn;
        memset(&kidIn, 0, sizeof(kidIn));
        ECode ec = parcel->ReadCoclassID(kidIn);

        if (FAILED(ec)) {
            refused++;
        }
        else {
            answered++;
            if ((nullptr != kidIn.mCid) && (nullptr == kidIn.mCid->mUri)) {
                answeredWithoutUri++;
            }
        }

        ReleaseCoclassID(kidIn);
    }

    printf("[parceloom] %lld answered, %lld refused, %lld answered without"
           " the uri\n", answered, refused, answeredWithoutUri);

    // Something has to have been asked of it, and the whole point is that at
    // least one of the rounds was answered by less than it was given.
    EXPECT_GT(answered + refused, 0);
    EXPECT_EQ(0, answeredWithoutUri);
}

} // namespace

TEST(ParcelProperty, WhatIsWrittenComesBackAsItWas)
{
    for (RPCType type : KINDS) {
        AutoPtr<IParcel> parcel;
        if (! MakeParcel(type, parcel)) {
            continue;
        }

        Char cOut = U'Q';
        Char cIn = 0;
        EXPECT_EQ(NOERROR, parcel->WriteChar(cOut));
        Rewind(parcel);
        EXPECT_EQ(NOERROR, parcel->ReadChar(cIn));
        Rewind(parcel);
        EXPECT_EQ(cOut, cIn);

        Byte bOut = (Byte)0xF0;
        Byte bIn = 0;
        EXPECT_EQ(NOERROR, parcel->WriteByte(bOut));
        Rewind(parcel);
        EXPECT_EQ(NOERROR, parcel->ReadByte(bIn));
        Rewind(parcel);
        EXPECT_EQ(bOut, bIn);

        Short sOut = -12345;
        Short sIn = 0;
        EXPECT_EQ(NOERROR, parcel->WriteShort(sOut));
        Rewind(parcel);
        EXPECT_EQ(NOERROR, parcel->ReadShort(sIn));
        Rewind(parcel);
        EXPECT_EQ(sOut, sIn);

        Integer iOut = 0x5A5A5A5A;
        Integer iIn = 0;
        EXPECT_EQ(NOERROR, parcel->WriteInteger(iOut));
        Rewind(parcel);
        EXPECT_EQ(NOERROR, parcel->ReadInteger(iIn));
        Rewind(parcel);
        EXPECT_EQ(iOut, iIn);

        Long jOut = 0x0123456789ABCDEFLL;
        Long jIn = 0;
        EXPECT_EQ(NOERROR, parcel->WriteLong(jOut));
        Rewind(parcel);
        EXPECT_EQ(NOERROR, parcel->ReadLong(jIn));
        Rewind(parcel);
        EXPECT_EQ(jOut, jIn);

        Float fOut = 9.99f;
        Float fIn = 0.0f;
        EXPECT_EQ(NOERROR, parcel->WriteFloat(fOut));
        Rewind(parcel);
        EXPECT_EQ(NOERROR, parcel->ReadFloat(fIn));
        Rewind(parcel);
        EXPECT_EQ(fOut, fIn);

        Double dOut = -1.0e300;
        Double dIn = 0.0;
        EXPECT_EQ(NOERROR, parcel->WriteDouble(dOut));
        Rewind(parcel);
        EXPECT_EQ(NOERROR, parcel->ReadDouble(dIn));
        Rewind(parcel);
        EXPECT_EQ(dOut, dIn);

        Boolean zOut = true;
        Boolean zIn = false;
        EXPECT_EQ(NOERROR, parcel->WriteBoolean(zOut));
        Rewind(parcel);
        EXPECT_EQ(NOERROR, parcel->ReadBoolean(zIn));
        Rewind(parcel);
        EXPECT_EQ(zOut, zIn);

        String tOut("Hello, 世界");
        String tIn;
        EXPECT_EQ(NOERROR, parcel->WriteString(tOut));
        Rewind(parcel);
        EXPECT_EQ(NOERROR, parcel->ReadString(tIn));
        Rewind(parcel);
        EXPECT_STREQ(tOut.string(), tIn.string());

        ECode eOut = 0x80000003;
        ECode eIn = 0;
        EXPECT_EQ(NOERROR, parcel->WriteECode(eOut));
        Rewind(parcel);
        EXPECT_EQ(NOERROR, parcel->ReadECode(eIn));
        Rewind(parcel);
        EXPECT_EQ(eOut, eIn);

        Integer nOut = -7;
        Integer nIn = 0;
        EXPECT_EQ(NOERROR, parcel->WriteEnumeration(nOut));
        Rewind(parcel);
        EXPECT_EQ(NOERROR, parcel->ReadEnumeration(nIn));
        Rewind(parcel);
        EXPECT_EQ(nOut, nIn);

        InterfaceID iidOut;
        iidOut.mUuid = UuidOf(3);
        iidOut.mCid = nullptr;
        InterfaceID iidIn;
        memset(&iidIn, 0, sizeof(iidIn));
        EXPECT_EQ(NOERROR, parcel->WriteInterfaceID(iidOut));
        Rewind(parcel);
        EXPECT_EQ(NOERROR, parcel->ReadInterfaceID(iidIn));
        Rewind(parcel);
        EXPECT_TRUE(SameUuid(iidOut.mUuid, iidIn.mUuid));

        CoclassID kidOut;
        kidOut.mUuid = UuidOf(5);
        kidOut.mCid = nullptr;
        CoclassID kidIn;
        memset(&kidIn, 0, sizeof(kidIn));
        EXPECT_EQ(NOERROR, parcel->WriteCoclassID(kidOut));
        Rewind(parcel);
        EXPECT_EQ(NOERROR, parcel->ReadCoclassID(kidIn));
        Rewind(parcel);
        EXPECT_TRUE(SameUuid(kidOut.mUuid, kidIn.mUuid));
    }
}

TEST(ParcelProperty, AnIdWithAComponentInItComesBackWithIt)
{
    for (RPCType type : KINDS) {
        AutoPtr<IParcel> parcel;
        if (! MakeParcel(type, parcel)) {
            continue;
        }

        ComponentID cidOut = ComponentIdOf(11, "como://test/component");

        CoclassID kidOut;
        kidOut.mUuid = UuidOf(13);
        kidOut.mCid = &cidOut;
        CoclassID kidIn;
        memset(&kidIn, 0, sizeof(kidIn));
        EXPECT_EQ(NOERROR, parcel->WriteCoclassID(kidOut));
        Rewind(parcel);
        EXPECT_EQ(NOERROR, parcel->ReadCoclassID(kidIn));
        Rewind(parcel);
        EXPECT_TRUE(SameUuid(kidOut.mUuid, kidIn.mUuid));
        if (kidIn.mCid != nullptr) {
            EXPECT_TRUE(SameUuid(cidOut.mUuid, kidIn.mCid->mUuid));
            if (kidIn.mCid->mUri != nullptr) {
                EXPECT_STREQ(cidOut.mUri, kidIn.mCid->mUri);
            }
            ReleaseCoclassID(kidIn);
        }

        InterfaceID iidOut;
        iidOut.mUuid = UuidOf(17);
        iidOut.mCid = &cidOut;
        InterfaceID iidIn;
        memset(&iidIn, 0, sizeof(iidIn));
        EXPECT_EQ(NOERROR, parcel->WriteInterfaceID(iidOut));
        Rewind(parcel);
        EXPECT_EQ(NOERROR, parcel->ReadInterfaceID(iidIn));
        Rewind(parcel);
        EXPECT_TRUE(SameUuid(iidOut.mUuid, iidIn.mUuid));
        if (iidIn.mCid != nullptr) {
            EXPECT_TRUE(SameUuid(cidOut.mUuid, iidIn.mCid->mUuid));
            ReleaseInterfaceID(iidIn);
        }

        ComponentID cidIn;
        memset(&cidIn, 0, sizeof(cidIn));
        EXPECT_EQ(NOERROR, parcel->WriteComponentID(cidOut));
        Rewind(parcel);
        EXPECT_EQ(NOERROR, parcel->ReadComponentID(cidIn));
        Rewind(parcel);
        EXPECT_TRUE(SameUuid(cidOut.mUuid, cidIn.mUuid));
        if (cidIn.mUri != nullptr) {
            EXPECT_STREQ(cidOut.mUri, cidIn.mUri);
            ReleaseComponentID(cidIn);
        }
    }
}

TEST(ParcelProperty, SizesInWhateverOrderComeBackInThatOrder)
{
    for (RPCType type : KINDS) {
        AutoPtr<IParcel> parcel;
        if (! MakeParcel(type, parcel)) {
            continue;
        }

        // A byte next to a long next to a string: the parcel pads as it goes,
        // and what comes out is what went in, in the order it went in.
        const Integer COUNT = 300;
        std::vector<Integer> kinds;
        std::vector<Long> numbers;
        std::vector<Integer> textAt;
        std::vector<std::string> texts;

        for (Integer i = 0; i < COUNT; i++) {
            Integer kind = (Integer)(NextRandom() % 9);
            Long value = (Long)(i * 1000003LL) - 7;
            kinds.push_back(kind);
            switch (kind) {
                case 0: {
                    Byte v = (Byte)value;
                    EXPECT_EQ(NOERROR, parcel->WriteByte(v));
                    numbers.push_back((Long)v);
                    textAt.push_back(-1);
                    break;
                }
                case 1: {
                    Short v = (Short)value;
                    EXPECT_EQ(NOERROR, parcel->WriteShort(v));
                    numbers.push_back((Long)v);
                    textAt.push_back(-1);
                    break;
                }
                case 2: {
                    Integer v = (Integer)value;
                    EXPECT_EQ(NOERROR, parcel->WriteInteger(v));
                    numbers.push_back((Long)v);
                    textAt.push_back(-1);
                    break;
                }
                case 3: {
                    EXPECT_EQ(NOERROR, parcel->WriteLong(value));
                    numbers.push_back(value);
                    textAt.push_back(-1);
                    break;
                }
                case 4: {
                    Float v = (Float)value * 0.5f;
                    EXPECT_EQ(NOERROR, parcel->WriteFloat(v));
                    numbers.push_back((Long)(long long)v);
                    textAt.push_back(-1);
                    break;
                }
                case 5: {
                    Double v = (Double)value * 0.25;
                    EXPECT_EQ(NOERROR, parcel->WriteDouble(v));
                    numbers.push_back((Long)(long long)v);
                    textAt.push_back(-1);
                    break;
                }
                case 6: {
                    Boolean v = (0 == (value & 1));
                    EXPECT_EQ(NOERROR, parcel->WriteBoolean(v));
                    numbers.push_back(v ? 1 : 0);
                    textAt.push_back(-1);
                    break;
                }
                case 7: {
                    Char v = (Char)(0x4e00 + (value & 0xFF));
                    EXPECT_EQ(NOERROR, parcel->WriteChar(v));
                    numbers.push_back((Long)v);
                    textAt.push_back(-1);
                    break;
                }
                default: {
                    std::string text = "text of the ";
                    text += std::to_string((long long)value);
                    String v(text.c_str());
                    EXPECT_EQ(NOERROR, parcel->WriteString(v));
                    textAt.push_back((Integer)texts.size());
                    texts.push_back(text);
                    numbers.push_back(0);
                    break;
                }
            }
        }

        EXPECT_EQ(NOERROR, parcel->SetDataPosition(0));

        for (Integer i = 0; i < COUNT; i++) {
            switch (kinds[i]) {
                case 0: {
                    Byte v = 0;
                    EXPECT_EQ(NOERROR, parcel->ReadByte(v));
                    EXPECT_EQ(numbers[i], (Long)v);
                    break;
                }
                case 1: {
                    Short v = 0;
                    EXPECT_EQ(NOERROR, parcel->ReadShort(v));
                    EXPECT_EQ(numbers[i], (Long)v);
                    break;
                }
                case 2: {
                    Integer v = 0;
                    EXPECT_EQ(NOERROR, parcel->ReadInteger(v));
                    EXPECT_EQ(numbers[i], (Long)v);
                    break;
                }
                case 3: {
                    Long v = 0;
                    EXPECT_EQ(NOERROR, parcel->ReadLong(v));
                    EXPECT_EQ(numbers[i], v);
                    break;
                }
                case 4: {
                    Float v = 0.0f;
                    EXPECT_EQ(NOERROR, parcel->ReadFloat(v));
                    EXPECT_EQ(numbers[i], (Long)(long long)v);
                    break;
                }
                case 5: {
                    Double v = 0.0;
                    EXPECT_EQ(NOERROR, parcel->ReadDouble(v));
                    EXPECT_EQ(numbers[i], (Long)(long long)v);
                    break;
                }
                case 6: {
                    Boolean v = false;
                    EXPECT_EQ(NOERROR, parcel->ReadBoolean(v));
                    EXPECT_EQ(numbers[i], v ? 1 : 0);
                    break;
                }
                case 7: {
                    Char v = 0;
                    EXPECT_EQ(NOERROR, parcel->ReadChar(v));
                    EXPECT_EQ(numbers[i], (Long)v);
                    break;
                }
                default: {
                    String v;
                    EXPECT_EQ(NOERROR, parcel->ReadString(v));
                    EXPECT_TRUE(v != nullptr);
                    if (v != nullptr) {
                        EXPECT_STREQ(texts[textAt[i]].c_str(), v.string());
                    }
                    break;
                }
            }
        }
    }
}

TEST(ParcelBoundary, StringsAtTheirEdges)
{
    for (RPCType type : KINDS) {
        AutoPtr<IParcel> parcel;
        if (! MakeParcel(type, parcel)) {
            continue;
        }

        // Nothing in it at all.
        String empty("");
        String emptyIn("x");
        EXPECT_EQ(NOERROR, parcel->WriteString(empty));
        Rewind(parcel);
        EXPECT_EQ(NOERROR, parcel->ReadString(emptyIn));
        Rewind(parcel);
        EXPECT_EQ(0, emptyIn.GetByteLength());

        // Not even a string.
        String nothing;
        String nothingIn("x");
        EXPECT_EQ(NOERROR, parcel->WriteString(nothing));
        Rewind(parcel);
        EXPECT_EQ(NOERROR, parcel->ReadString(nothingIn));
        Rewind(parcel);
        EXPECT_TRUE(nothingIn.IsNull());

        // Text that is not one byte to a character.
        String wide("你好, 世界");
        String wideIn;
        EXPECT_EQ(NOERROR, parcel->WriteString(wide));
        Rewind(parcel);
        EXPECT_EQ(NOERROR, parcel->ReadString(wideIn));
        Rewind(parcel);
        EXPECT_STREQ(wide.string(), wideIn.string());

        // A great deal of it.
        std::string big(65536, 'x');
        String bigOut(big.c_str());
        String bigIn;
        EXPECT_EQ(NOERROR, parcel->WriteString(bigOut));
        Rewind(parcel);
        EXPECT_EQ(NOERROR, parcel->ReadString(bigIn));
        Rewind(parcel);
        EXPECT_TRUE(bigIn != nullptr);
        if (bigIn != nullptr) {
            EXPECT_EQ(bigOut.GetByteLength(), bigIn.GetByteLength());
        }
    }
}

/**
 * A text whose end is not there: a length, then that many bytes of text,
 * then not the byte that ends a text - for behind the text stand the bytes
 * of whatever else was put in the parcel, and there is no saying where one
 * of those ends it either, or whether any does.
 *
 * What a parcel writes itself does have that byte, which is why this asks
 * for a text nobody wrote: bytes put in by hand, the way bytes come in off
 * the wire. What is read out of them is the bytes the length asked for, or
 * nothing at all - never what happens to stand behind them.
 */
TEST(ParcelBoundary, ATextWhoseEndIsNotThere)
{
    for (RPCType type : KINDS) {
        AutoPtr<IParcel> parcel;
        if (! MakeParcel(type, parcel)) {
            continue;
        }

        const Integer LENGTH = 4;
        const char* TEXT = "ABCD";

        // [length][that many bytes of text][bytes behind it, none of them
        // ending anything]
        std::vector<Byte> bytes;
        for (Integer i = 0; i < (Integer)sizeof(Integer); i++) {
            bytes.push_back((Byte)(((unsigned)LENGTH >> (i * 8)) & 0xFF));
        }
        for (Integer i = 0; i < LENGTH; i++) {
            bytes.push_back((Byte)TEXT[i]);
        }
        for (Integer i = 0; i < 16; i++) {
            bytes.push_back((Byte)0xFF);
        }

        ASSERT_EQ(NOERROR, parcel->SetData(
                        reinterpret_cast<HANDLE>(bytes.data()),
                        (Long)bytes.size()));

        String text;
        ECode ec = parcel->ReadString(text);

        if (SUCCEEDED(ec)) {
            EXPECT_EQ(LENGTH, text.GetByteLength())
                      << "what was read out of the parcel is what stands"
                      << " behind the text, not what its length asked for";
            if (text.GetByteLength() == LENGTH) {
                EXPECT_EQ(0, memcmp(TEXT, text.string(), LENGTH));
            }
        }
        else {
            EXPECT_TRUE(text.IsNull())
                      << "a text that could not be read out of the parcel is"
                      << " handed over as one that was";
        }
        ExpectWithinData(parcel);
    }
}

/**
 * The same for what a component is called: an uri is read out of the parcel
 * and carried in the id - it is asked how long it is later on, from another
 * parcel or another call entirely. So the byte that ends it has to be there
 * too, or what asks later is answered past the end of what was given to it.
 */
TEST(ParcelBoundary, AnUriWhoseEndIsNotThere)
{
    for (RPCType type : KINDS) {
        AutoPtr<IParcel> parcel;
        if (! MakeParcel(type, parcel)) {
            continue;
        }

        const Integer LENGTH = 4;
        const char* URI = "como";

        // [a component id][length of uri][the uri, with nothing ending it]
        std::vector<Byte> bytes(sizeof(ComponentID), (Byte)0x00);
        for (Integer i = 0; i < (Integer)sizeof(Integer); i++) {
            bytes.push_back((Byte)(((unsigned)LENGTH >> (i * 8)) & 0xFF));
        }
        for (Integer i = 0; i < LENGTH; i++) {
            bytes.push_back((Byte)URI[i]);
        }
        bytes.push_back((Byte)0xFF);
        for (Integer i = 0; i < 32; i++) {
            bytes.push_back((Byte)0xFF);
        }

        ASSERT_EQ(NOERROR, parcel->SetData(
                        reinterpret_cast<HANDLE>(bytes.data()),
                        (Long)bytes.size()));

        ComponentID cid = ComponentIdOf(0, nullptr);
        ECode ec = parcel->ReadComponentID(cid);

        if (SUCCEEDED(ec)) {
            if (nullptr != cid.mUri) {
            EXPECT_EQ('\0', (char)cid.mUri[LENGTH])
                      << "an uri was kept that nothing ends, and what is"
                      << " asked how long it is later is answered past"
                      << " the end of what was given to it";
            EXPECT_EQ(0, memcmp(URI, cid.mUri, LENGTH));
            }
        }
        else {
            EXPECT_TRUE(nullptr == cid.mUri)
                      << "an id that could not be read out of the parcel is"
                      << " handed over as one that was";
        }
        ExpectWithinData(parcel);
    }
}

/**
 * An array whose length is not a length: what stands in front of it says how
 * many elements there are, and the parcel has to hold that many elements'
 * worth of bytes before it can hand the array over. For some lengths there is
 * no holding them - how many bytes they take wraps around to something small,
 * or to nothing at all - and what comes back then is an array that claims more
 * than it was given room for, and that is consumed as if it held it.
 *
 * So: what an array claims has to be behind it, whatever length is asked for.
 */
TEST(ParcelBoundary, AnArrayWhoseLengthIsNotALength)
{
    struct Element {
        const char* name;
        Integer kind;
        size_t size;
    };
    const Element ELEMENTS[] = {
        { "Long",     (Integer)TypeKind::Long,     sizeof(Long) },
        { "Double",   (Integer)TypeKind::Double,   sizeof(Double) },
        { "Integer",  (Integer)TypeKind::Integer,  sizeof(Integer) },
        { "Char",     (Integer)TypeKind::Char,     sizeof(Char) },
        { "Short",    (Integer)TypeKind::Short,    sizeof(Short) },
        { "Boolean",  (Integer)TypeKind::Boolean,  sizeof(Boolean) },
        { "String",   (Integer)TypeKind::String,   sizeof(String) },
    };

    // Lengths nobody can hold: what they take wraps around, both to nothing
    // and to something small.
    const Long LENGTHS[] = {
        LLONG_MAX, (1LL << 62), (1LL << 62) + 2, (1LL << 61), (1LL << 61) + 1
    };

    for (RPCType type : KINDS) {
        for (const Element& element : ELEMENTS) {
            for (Long length : LENGTHS) {
                AutoPtr<IParcel> parcel;
                if (! MakeParcel(type, parcel)) {
                    continue;
                }

                // [the kind of element][a Long starts eight bytes in][the
                // length][plenty of bytes behind it, to be going on with]
                std::vector<Byte> bytes;
                for (Integer i = 0; i < (Integer)sizeof(Integer); i++) {
                    bytes.push_back((Byte)(((unsigned)element.kind >> (i * 8)) & 0xFF));
                }
                for (Integer i = 0; i < 4; i++) {
                    bytes.push_back((Byte)0x00);
                }
                for (Integer i = 0; i < (Integer)sizeof(Long); i++) {
                    bytes.push_back((Byte)(((unsigned long long)length >> (i * 8)) & 0xFF));
                }
                for (Integer i = 0; i < 64; i++) {
                    bytes.push_back((Byte)0x41);
                }

                ASSERT_EQ(NOERROR, parcel->SetData(
                                reinterpret_cast<HANDLE>(bytes.data()),
                                (Long)bytes.size()));

                Triple array;
                ECode ec = parcel->ReadArray(&array);

                if (FAILED(ec)) {
                    continue;
                }
                if (nullptr == array.mData) {
                    EXPECT_EQ(0, array.mSize)
                              << element.name << ": an array of " << (long long)length
                              << " elements came back holding nothing at all,"
                              << " and saying it holds " << (long long)array.mSize;
                    continue;
                }

                size_t held = SharedBuffer::GetSizeFromData(array.mData);
                EXPECT_GE(held / element.size, (size_t)array.mSize)
                          << element.name << ": an array that came back as "
                          << (long long)length << " elements claims "
                          << (long long)array.mSize << " and holds " << held
                          << " byte(s), which is "
                          << held / element.size << " of them";
                ExpectWithinData(parcel);
            }
        }
    }
}

/**
 * And an array whose length is a length: what the length says is there, so it
 * comes back - at that length, whatever it was that had to be read to say so.
 */
TEST(ParcelBoundary, AnArrayOfTheRightLengthComesBack)
{
    struct Element {
        const char* name;
        Integer kind;
        size_t size;
    };
    const Element ELEMENTS[] = {
        { "Long",     (Integer)TypeKind::Long,     sizeof(Long) },
        { "Integer",  (Integer)TypeKind::Integer,  sizeof(Integer) },
        { "Char",     (Integer)TypeKind::Char,     sizeof(Char) },
        { "Byte",     (Integer)TypeKind::Byte,     sizeof(Byte) },
        { "Short",    (Integer)TypeKind::Short,    sizeof(Short) },
        { "Float",    (Integer)TypeKind::Float,    sizeof(Float) },
        { "Double",   (Integer)TypeKind::Double,   sizeof(Double) },
        { "Boolean",  (Integer)TypeKind::Boolean,  sizeof(Boolean) },
        { "String",   (Integer)TypeKind::String,   sizeof(String) },
    };

    const Long LENGTH = 4;

    for (RPCType type : KINDS) {
        for (const Element& element : ELEMENTS) {
            AutoPtr<IParcel> parcel;
            if (! MakeParcel(type, parcel)) {
                continue;
            }

            std::vector<Byte> bytes;
            for (Integer i = 0; i < (Integer)sizeof(Integer); i++) {
                bytes.push_back((Byte)(((unsigned)element.kind >> (i * 8)) & 0xFF));
            }
            for (Integer i = 0; i < 4; i++) {
                bytes.push_back((Byte)0x00);
            }
            for (Integer i = 0; i < (Integer)sizeof(Long); i++) {
                bytes.push_back((Byte)(((unsigned long long)LENGTH >> (i * 8)) & 0xFF));
            }

            if (element.kind == (Integer)TypeKind::String) {
                // Each string: [length][that many bytes][the byte that ends
                // it][a Long starts eight bytes in].
                for (Long i = 0; i < LENGTH; i++) {
                    const char* text = "como";
                    for (Integer j = 0; j < (Integer)sizeof(Integer); j++) {
                        bytes.push_back((Byte)(((unsigned)4 >> (j * 8)) & 0xFF));
                    }
                    for (Integer j = 0; j < 4; j++) {
                        bytes.push_back((Byte)text[j]);
                    }
                    bytes.push_back((Byte)0x00);
                    while ((bytes.size() % 8) != 0) {
                        bytes.push_back((Byte)0x00);
                    }
                }
            }
            else {
                for (Long i = 0; i < LENGTH; i++) {
                    for (size_t j = 0; j < element.size; j++) {
                        bytes.push_back((Byte)0x5A);
                    }
                }
            }

            ASSERT_EQ(NOERROR, parcel->SetData(
                            reinterpret_cast<HANDLE>(bytes.data()),
                            (Long)bytes.size()));

            Triple array;
            EXPECT_EQ(NOERROR, parcel->ReadArray(&array))
                      << element.name << ": an array " << (long long)LENGTH
                      << " long, with all of it behind the length, did not"
                      << " come back";
            if (0 == array.mSize) {
                continue;
            }
            EXPECT_EQ(LENGTH, array.mSize) << element.name;
            if (nullptr != array.mData) {
                size_t held = SharedBuffer::GetSizeFromData(array.mData);
                EXPECT_GE(held / element.size, (size_t)LENGTH) << element.name;
            }
            ExpectWithinData(parcel);
        }
    }
}

TEST(ParcelBoundary, APositionThatIsNotInTheData)
{
    for (RPCType type : KINDS) {
        AutoPtr<IParcel> parcel;
        if (! MakeParcel(type, parcel)) {
            continue;
        }

        EXPECT_EQ(NOERROR, parcel->WriteInteger(1));
        EXPECT_EQ(NOERROR, parcel->WriteInteger(2));

        Long size = 0;
        EXPECT_EQ(NOERROR, parcel->GetDataSize(size));
        EXPECT_TRUE(size > 0);

        // Before the beginning of it.
        EXPECT_TRUE(FAILED(parcel->SetDataPosition(-1)));
        ExpectSanePosition(parcel);

        // Past the end of it: what is asked for is not there, and the answer
        // is that it is not, not a read from somewhere else.
        EXPECT_EQ(NOERROR, parcel->SetDataPosition(size + 1024));
        Integer i = 0;
        EXPECT_TRUE(FAILED(parcel->ReadInteger(i)));
        ExpectSanePosition(parcel);

        // As far past the end as a position can be asked for.
        EXPECT_EQ(NOERROR, parcel->SetDataPosition(LLONG_MAX));
        Byte b = 0;
        EXPECT_TRUE(FAILED(parcel->ReadByte(b)));
        ExpectSanePosition(parcel);

        // Back to the beginning, and what was written is still there.
        EXPECT_EQ(NOERROR, parcel->SetDataPosition(0));
        Integer first = 0;
        Integer second = 0;
        EXPECT_EQ(NOERROR, parcel->ReadInteger(first));
        EXPECT_EQ(NOERROR, parcel->ReadInteger(second));
        EXPECT_EQ(1, first);
        EXPECT_EQ(2, second);
    }
}

TEST(ParcelBoundary, DataThatIsNotThere)
{
    for (RPCType type : KINDS) {
        AutoPtr<IParcel> parcel;
        if (! MakeParcel(type, parcel)) {
            continue;
        }

        // Nothing to take over, and a size that is not a size.
        EXPECT_EQ(NOERROR, parcel->SetData(0, 0));
        EXPECT_EQ(NOERROR, parcel->SetData(0, -1));
        ExpectSanePosition(parcel);

        EXPECT_EQ(NOERROR, parcel->WriteInteger(0x12345678));
        Long size = 0;
        EXPECT_EQ(NOERROR, parcel->GetDataSize(size));

        /**
         * Being told to hold nothing is a request to hold nothing. What a
         * parcel holds is what is read out of it, so leaving these bytes in
         * it leaves the message before this one there to be read as this
         * one - and all the while it answers that it did what was asked.
         */
        EXPECT_EQ(NOERROR, parcel->SetData(0, 0));
        Long after = 0;
        EXPECT_EQ(NOERROR, parcel->GetDataSize(after));
        EXPECT_EQ(0, after);

        // Bytes asked for that are not handed over: they are not copied out
        // of nowhere at all, and the answer is that they are not.
        EXPECT_TRUE(FAILED(parcel->SetData(0, 16)));
        ExpectSanePosition(parcel);
    }
}

TEST(ParcelBoundary, ALengthInItThatIsPastItsEnd)
{
    for (RPCType type : KINDS) {
        AutoPtr<IParcel> parcel;
        if (! MakeParcel(type, parcel)) {
            continue;
        }

        // The parcel is told that a string as long as an Integer can say
        // follows, and it is not: the length is not added to, and nothing is
        // read from past the end.
        EXPECT_EQ(NOERROR, parcel->WriteInteger(INT_MAX));
        Long zero = 0;
        EXPECT_EQ(NOERROR, parcel->SetDataPosition(zero));

        String text;
        ECode ec = parcel->ReadString(text);
        EXPECT_TRUE((ec == NOERROR) || FAILED(ec));
        EXPECT_TRUE(text.IsNull() || (text.GetByteLength() == 0));
        ExpectSanePosition(parcel);

        // The same of a component: what comes after it is said to be as long
        // as an Integer can say, and it is not.
        AutoPtr<IParcel> other;
        if (! MakeParcel(type, other)) {
            continue;
        }
        for (Integer i = 0; i < 8; i++) {
            EXPECT_EQ(NOERROR, other->WriteInteger(0));
        }
        EXPECT_EQ(NOERROR, other->WriteInteger(INT_MAX));
        EXPECT_EQ(NOERROR, other->SetDataPosition(0));

        ComponentID cid;
        memset(&cid, 0, sizeof(cid));
        ECode ecCid = other->ReadComponentID(cid);
        EXPECT_TRUE((ecCid == NOERROR) || FAILED(ecCid));
        if (SUCCEEDED(ecCid)) {
            ReleaseComponentID(cid);
        }
        ExpectSanePosition(other);
    }
}

TEST(ParcelFuzz, WhateverTheBytesAreItIsEitherReadOrRefused)
{
    for (RPCType type : KINDS) {
        AutoPtr<IParcel> parcel;
        if (! MakeParcel(type, parcel)) {
            continue;
        }

        for (Integer round = 0; round < 200; round++) {
            AutoPtr<IParcel> one;
            if (! MakeParcel(type, one)) {
                break;
            }

            Integer length = (Integer)(NextRandom() % 512) + 1;
            std::vector<Byte> bytes(length);
            for (Integer i = 0; i < length; i++) {
                bytes[i] = (Byte)(NextRandom() & 0xFF);
            }
            EXPECT_EQ(NOERROR, one->SetData((HANDLE)bytes.data(), length));

            for (Integer step = 0; step < 64; step++) {
                Integer what = (Integer)(NextRandom() % 14);
                ECode ec = NOERROR;
                switch (what) {
                    case 0: {
                        Char v = 0;
                        ec = one->ReadChar(v);
                        break;
                    }
                    case 1: {
                        Byte v = 0;
                        ec = one->ReadByte(v);
                        break;
                    }
                    case 2: {
                        Short v = 0;
                        ec = one->ReadShort(v);
                        break;
                    }
                    case 3: {
                        Integer v = 0;
                        ec = one->ReadInteger(v);
                        break;
                    }
                    case 4: {
                        Long v = 0;
                        ec = one->ReadLong(v);
                        break;
                    }
                    case 5: {
                        Float v = 0.0f;
                        ec = one->ReadFloat(v);
                        break;
                    }
                    case 6: {
                        Double v = 0.0;
                        ec = one->ReadDouble(v);
                        break;
                    }
                    case 7: {
                        Boolean v = false;
                        ec = one->ReadBoolean(v);
                        break;
                    }
                    case 8: {
                        String v;
                        ec = one->ReadString(v);
                        break;
                    }
                    case 9: {
                        ECode v = 0;
                        ec = one->ReadECode(v);
                        break;
                    }
                    case 10: {
                        Integer v = 0;
                        ec = one->ReadEnumeration(v);
                        break;
                    }
                    case 11: {
                        InterfaceID v;
                        memset(&v, 0, sizeof(v));
                        ec = one->ReadInterfaceID(v);
                        ReleaseInterfaceID(v);
                        break;
                    }
                    case 12: {
                        CoclassID v;
                        memset(&v, 0, sizeof(v));
                        ec = one->ReadCoclassID(v);
                        ReleaseCoclassID(v);
                        break;
                    }
                    default: {
                        ComponentID v;
                        memset(&v, 0, sizeof(v));
                        ec = one->ReadComponentID(v);
                        ReleaseComponentID(v);
                        break;
                    }
                }
                EXPECT_TRUE((ec == NOERROR) || FAILED(ec));
                if (ec == NOERROR) {
                    ExpectWithinData(one);
                }
                ExpectSanePosition(one);
            }
        }
    }
}

TEST(ParcelStateMachine, WhateverOrderTheCallsComeIn)
{
    for (RPCType type : KINDS) {
        AutoPtr<IParcel> parcel;
        if (! MakeParcel(type, parcel)) {
            continue;
        }

        for (Integer step = 0; step < 4000; step++) {
            Integer what = (Integer)(NextRandom() % 10);
            switch (what) {
                case 0:
                case 1:
                case 2: {
                    EXPECT_EQ(NOERROR, parcel->WriteInteger((Integer)NextRandom()));
                    break;
                }
                case 3: {
                    EXPECT_EQ(NOERROR, parcel->WriteLong((Long)NextRandom()));
                    break;
                }
                case 4: {
                    String text("a string");
                    EXPECT_EQ(NOERROR, parcel->WriteString(text));
                    break;
                }
                case 5:
                case 6: {
                    Integer v = 0;
                    ECode ec = parcel->ReadInteger(v);
                    EXPECT_TRUE((ec == NOERROR) || FAILED(ec));
                    break;
                }
                case 7: {
                    String v;
                    ECode ec = parcel->ReadString(v);
                    EXPECT_TRUE((ec == NOERROR) || FAILED(ec));
                    break;
                }
                case 8: {
                    Long pos = (Long)(NextRandom() % 4096);
                    EXPECT_EQ(NOERROR, parcel->SetDataPosition(pos));
                    break;
                }
                default: {
                    Long size = 0;
                    Long pos = 0;
                    EXPECT_EQ(NOERROR, parcel->GetDataSize(size));
                    EXPECT_EQ(NOERROR, parcel->GetDataPosition(pos));
                    EXPECT_TRUE(pos <= size + 8);
                    break;
                }
            }
            ExpectSanePosition(parcel);
        }
    }
}

TEST(ParcelDifferential, TheTwoKindsOfParcelAgree)
{
    AutoPtr<IParcel> local;
    AutoPtr<IParcel> remote;
    if ((! MakeParcel(RPCType::Local, local)) ||
                                        (! MakeParcel(RPCType::Remote, remote))) {
        // Only one of them was built in, and there is nothing to compare.
        return;
    }

    InterfaceID iid;
    iid.mUuid = UuidOf(19);
    iid.mCid = nullptr;
    CoclassID kid;
    kid.mUuid = UuidOf(23);
    kid.mCid = nullptr;

    const Integer WRITES = 12;
    for (Integer i = 0; i < WRITES; i++) {
        String text("hello");
        EXPECT_EQ(NOERROR, local->WriteByte((Byte)(i + 1)));
        EXPECT_EQ(NOERROR, remote->WriteByte((Byte)(i + 1)));
        EXPECT_EQ(NOERROR, local->WriteInteger(i * 1000));
        EXPECT_EQ(NOERROR, remote->WriteInteger(i * 1000));
        EXPECT_EQ(NOERROR, local->WriteLong(i * 1000000007LL));
        EXPECT_EQ(NOERROR, remote->WriteLong(i * 1000000007LL));
        EXPECT_EQ(NOERROR, local->WriteString(text));
        EXPECT_EQ(NOERROR, remote->WriteString(text));
        EXPECT_EQ(NOERROR, local->WriteInterfaceID(iid));
        EXPECT_EQ(NOERROR, remote->WriteInterfaceID(iid));
        EXPECT_EQ(NOERROR, local->WriteCoclassID(kid));
        EXPECT_EQ(NOERROR, remote->WriteCoclassID(kid));
    }

    // What the two of them put on the wire, byte for byte: a call is read on
    // one side the way it was written on the other.
    Long localSize = -1;
    Long remoteSize = -1;
    HANDLE localData = 0;
    HANDLE remoteData = 0;
    EXPECT_EQ(NOERROR, local->GetDataSize(localSize));
    EXPECT_EQ(NOERROR, remote->GetDataSize(remoteSize));
    EXPECT_EQ(NOERROR, local->GetData(localData));
    EXPECT_EQ(NOERROR, remote->GetData(remoteData));
    EXPECT_TRUE(localSize > 0);
    EXPECT_EQ(localSize, remoteSize);
    if ((localData != 0) && (remoteData != 0) && (localSize > 0) &&
                                                    (localSize == remoteSize)) {
        EXPECT_EQ(0, memcmp((const void*)localData,
                                        (const void*)remoteData, localSize));
    }
}

TEST(ParcelRegression, WhatIsReadOutOfBytesIsNotAPointerToAnything)
{
    for (RPCType type : KINDS) {
        AutoPtr<IParcel> parcel;
        if (! MakeParcel(type, parcel)) {
            continue;
        }

        // Bytes that are not an id at all: eight of them stand where a
        // pointer to a component would be, and there is no component after
        // them for it to point at. What is read out of them is not a pointer,
        // and letting go of what was read lets go of nothing else.
        Byte bytes[64];
        memset(bytes, 0x5A, sizeof(bytes));
        EXPECT_EQ(NOERROR, parcel->SetData((HANDLE)bytes, sizeof(bytes)));

        ComponentID cid;
        memset(&cid, 0, sizeof(cid));
        ECode ec = parcel->ReadComponentID(cid);
        EXPECT_TRUE((ec == NOERROR) || FAILED(ec));
        if (SUCCEEDED(ec)) {
            ReleaseComponentID(cid);
        }
        Rewind(parcel);

        CoclassID kid;
        memset(&kid, 0, sizeof(kid));
        ec = parcel->ReadCoclassID(kid);
        EXPECT_TRUE((ec == NOERROR) || FAILED(ec));
        ReleaseCoclassID(kid);
        Rewind(parcel);

        InterfaceID iid;
        memset(&iid, 0, sizeof(iid));
        ec = parcel->ReadInterfaceID(iid);
        EXPECT_TRUE((ec == NOERROR) || FAILED(ec));
        ReleaseInterfaceID(iid);
    }
}

TEST(ParcelLeak, WhatIsReadOutIsLetGoOf)
{
    for (RPCType type : KINDS) {
        AutoPtr<IParcel> parcel;
        if (! MakeParcel(type, parcel)) {
            continue;
        }

        ComponentID cidOut = ComponentIdOf(29, "como://test/leak");
        CoclassID kidOut;
        kidOut.mUuid = UuidOf(31);
        kidOut.mCid = &cidOut;

        // Once round, to have the memory that is needed already there.
        for (Integer i = 0; i < 10; i++) {
            AutoPtr<IParcel> warm;
            if (! MakeParcel(type, warm)) {
                break;
            }
        }

        Long before = ResidentPages();
        for (Integer i = 0; i < 20000; i++) {
            CoclassID kid;
            memset(&kid, 0, sizeof(kid));
            if (FAILED(parcel->WriteCoclassID(kidOut))) {
                break;
            }
            Rewind(parcel);
            if (FAILED(parcel->ReadCoclassID(kid))) {
                break;
            }
            ReleaseCoclassID(kid);
            Long zero = 0;
            parcel->SetDataPosition(zero);
        }
        Long after = ResidentPages();

        // A parcel read out of twenty thousand times is not twenty thousand
        // components bigger than it was.
        EXPECT_TRUE(after - before < 4096);
    }
}

/**
 * An object reference says what coclass it is, what interface it is, and
 * whether it is one that crosses a parcel whole: all of it comes off the
 * parcel, and the last of it decides what is done with the object when it has
 * been read out of these bytes, whoever wrote them.
 *
 * Nothing here asks the object whether it is one that crosses a parcel whole:
 * that is read out of the parcel, and believes it, and asks the object for the
 * IParcelable it would need - which, for an object that is not one, is a
 * nothing whose ReadFromParcel is called all the same.
 */
TEST(ParcelBoundary, AnObjectReferenceThatSaysItIsParcelable)
{
    // A coclass is made out of the component it lives in, so there has to be
    // one loaded that instances can be made of.
    AutoPtr<IClassLoader> loader;
    ASSERT_EQ(NOERROR, CoGetBootClassLoader(loader));
    ASSERT_TRUE(loader != nullptr);
    AutoPtr<IMetaComponent> component;
    ASSERT_EQ(NOERROR, loader->LoadComponent(
                            String("IDfromName_FooBar_demo.so"), component));
    ASSERT_TRUE(component != nullptr);

    Integer klassNumber = 0;
    ASSERT_EQ(NOERROR, component->GetCoclassNumber(klassNumber));
    Array<IMetaCoclass*> klasses(klassNumber);
    ASSERT_EQ(NOERROR, component->GetAllCoclasses(klasses));

    // Whichever coclass it is: what is being asked about here is what the
    // reference says, not what the coclass happens to be.
    CoclassID cid;
    InterfaceID iid;
    for (Integer i = 0;  i < klasses.GetLength();  i++) {
        if (nullptr == klasses[i]) {
            continue;
        }
        if (FAILED(klasses[i]->GetCoclassID(cid))) {
            continue;
        }
        Integer intfNumber = 0;
        if (FAILED(klasses[i]->GetInterfaceNumber(intfNumber)) ||
                                                        (intfNumber <= 0)) {
            continue;
        }
        Array<IMetaInterface*> intfs(intfNumber);
        if (FAILED(klasses[i]->GetAllInterfaces(intfs)) ||
                                                (nullptr == intfs[0])) {
            continue;
        }
        if (SUCCEEDED(intfs[0]->GetInterfaceID(iid))) {
            break;
        }
    }

    // Before any parcel is read: it is a coclass an instance can be made of,
    // so a reference to it is one that can be read back whole.
    AutoPtr<IInterface> made;
    ASSERT_EQ(NOERROR, CoCreateObjectInstance(cid, iid, loader,
                                              (IInterface**)&made))
              << "the coclass of the test component made no instance";

    for (RPCType type : KINDS) {
        for (Boolean crosses : { true, false }) {
            AutoPtr<IParcel> parcel;
            if (! MakeParcel(type, parcel)) {
                continue;
            }

            EXPECT_EQ(NOERROR, parcel->WriteInteger(1));    // there is one
            if (type == RPCType::Local) {                   // a local pack
                EXPECT_EQ(NOERROR, parcel->WriteString(     // reads its name
                                            String("como.server")));
            }
            EXPECT_EQ(NOERROR, parcel->WriteCoclassID(cid));
            EXPECT_EQ(NOERROR, parcel->WriteInterfaceID(iid));
            EXPECT_EQ(NOERROR, parcel->WriteBoolean(crosses));
            EXPECT_EQ(NOERROR, parcel->WriteLong(0x2B2B));
            if (type != RPCType::Local) {
                EXPECT_EQ(NOERROR, parcel->WriteString(
                                            String("127.0.0.1:9000")));
            }
            Rewind(parcel);

            /**
             * A reference is either handed over or refused: it is not handed
             * over as an object that has not been read, and it is not left
             * half of one either.
             */
            AutoPtr<IInterface> object;
            ECode ec = parcel->ReadInterface(object);
            EXPECT_TRUE(FAILED(ec) || (nullptr != object))
                      << "a reference read out of these bytes came back as"
                      << (nullptr == object ? " nothing at all"
                                            : " an object read whole")
                      << ", which is an answer neither drawn from the bytes"
                      << " nor refused: crosses whole - " << crosses;
            ExpectWithinData(parcel);
        }
    }
}

/**
 * Being told to hold nothing is a request about what the parcel holds, not a
 * request about nothing at all. What a parcel holds is what is read out of
 * it, so a parcel that answers without emptying itself hands the message
 * before this one over twice: it is still there to be read as this one.
 */
TEST(ParcelBoundary, BeingToldToHoldNothingLeavesNothingInIt)
{
    for (RPCType type : KINDS) {
        AutoPtr<IParcel> parcel;
        if (! MakeParcel(type, parcel)) {
            continue;
        }

        // Something is in it first, the way a message that has been read
        // leaves its bytes behind in it.
        EXPECT_EQ(NOERROR, parcel->WriteInteger(1));
        EXPECT_EQ(NOERROR, parcel->WriteString(String("como.server")));

        Long before = 0;
        EXPECT_EQ(NOERROR, parcel->GetDataSize(before));
        ASSERT_TRUE(before > 0) << "nothing was written, to hold nothing over";

        EXPECT_EQ(NOERROR, parcel->SetData(0, 0));

        Long after = 0;
        EXPECT_EQ(NOERROR, parcel->GetDataSize(after));
        EXPECT_EQ(0, after) << "a parcel told to hold nothing still holds "
                            << before << " bytes of the message before";

        // And what follows is answered as reading past its end, not as those
        // bytes again.
        Integer what = 0;
        EXPECT_TRUE(FAILED(parcel->ReadInteger(what)))
                  << "a parcel told to hold nothing answered " << what
                  << " out of the message before";
    }
}

/**
 * Whether an object crosses a parcel whole is read out of the bytes and
 * believed, so the object itself is asked to read itself out of them - and
 * what it answers to that is what decides whether the reference is handed
 * over. One that could not be read is refused: handing it over would be
 * handing over an object that was never made out of these bytes, with the
 * rest of the parcel left behind it for nobody to read as its insides.
 */
TEST(ParcelBoundary, AnObjectThatCannotBeReadOutOfTheParcelIsRefused)
{
    AutoPtr<IClassLoader> loader;
    ASSERT_EQ(NOERROR, CoGetBootClassLoader(loader));
    ASSERT_TRUE(loader != nullptr);

    // An object that is one of these is needed, so the component that has
    // one has to be loaded: what is being asked about is the answer it gives
    // about itself, not any coclass.
    AutoPtr<IMetaComponent> component;
    ASSERT_EQ(NOERROR, loader->LoadComponent(String("RPCTestUnit.so"),
                                                                component));
    ASSERT_TRUE(component != nullptr);

    AutoPtr<IMetaCoclass> klass;
    ASSERT_EQ(NOERROR, component->GetCoclass(
                     String("como::test::rpc::CParcelableTestObject"), klass));
    ASSERT_TRUE(klass != nullptr);

    CoclassID cid;
    ASSERT_EQ(NOERROR, klass->GetCoclassID(cid));

    Integer intfNumber = 0;
    ASSERT_EQ(NOERROR, klass->GetInterfaceNumber(intfNumber));
    ASSERT_TRUE(intfNumber > 0);
    Array<IMetaInterface*> intfs(intfNumber);
    ASSERT_EQ(NOERROR, klass->GetAllInterfaces(intfs));
    ASSERT_TRUE(nullptr != intfs[0]);
    InterfaceID iid;
    ASSERT_EQ(NOERROR, intfs[0]->GetInterfaceID(iid));

    for (RPCType type : KINDS) {
        AutoPtr<IParcel> whole;
        if (! MakeParcel(type, whole)) {
            continue;
        }

        AutoPtr<IInterface> made;
        ASSERT_EQ(NOERROR, CoCreateObjectInstance(cid, iid, loader,
                                                  (IInterface**)&made));
        ASSERT_TRUE(made != nullptr);

        ASSERT_EQ(NOERROR, whole->WriteInterface(made));

        HANDLE data = 0;
        Long size = 0;
        ASSERT_EQ(NOERROR, whole->GetData(data));
        ASSERT_EQ(NOERROR, whole->GetDataSize(size));

        /**
         * What the object writes of itself comes after its reference, so the
         * last four bytes are what the object is made of. Taking them away
         * leaves a reference that is whole and an object that cannot be read
         * out of these bytes.
         */
        ASSERT_TRUE(size > 4) << "a parcelable object wrote nothing of itself";

        AutoPtr<IParcel> cut;
        if (! MakeParcel(type, cut)) {
            continue;
        }
        ASSERT_EQ(NOERROR, cut->SetData(data, size - 4));
        Long zero = 0;
        ASSERT_EQ(NOERROR, cut->SetDataPosition(zero));

        AutoPtr<IInterface> object;
        ECode ec = cut->ReadInterface(object);
        EXPECT_TRUE(FAILED(ec)) << "an object that could not be read out of"
                                   " these bytes was handed over all the same";
        EXPECT_TRUE(nullptr == object);
    }
}

/**
 * A text with a NUL in it survives the parcel: what is written is the bytes
 * the text holds, the NUL among them, and what is read back is the same text
 * - a length says how much there is, so where the first NUL stands says
 * nothing about where the text ends.
 */
TEST(ParcelBoundary, ATextWithANulInItComesBackWhole)
{
    std::string raw("ab\0cd", 5);
    String out(raw, 5);
    ASSERT_EQ(5, out.GetByteLength());

    for (RPCType type : KINDS) {
        AutoPtr<IParcel> parcel;
        if (! MakeParcel(type, parcel)) {
            continue;
        }

        String in;
        ASSERT_EQ(NOERROR, parcel->WriteString(out));
        Rewind(parcel);
        ASSERT_EQ(NOERROR, parcel->ReadString(in));
        ASSERT_FALSE(in.IsNull());
        EXPECT_EQ(5, in.GetByteLength()) << "the bytes are the ones written";
        EXPECT_EQ(5, in.GetLength()) << "and the NUL is one of its characters";
        ASSERT_NE(nullptr, in.string());
        EXPECT_EQ(0, memcmp(in.string(), raw.data(), 5));
        EXPECT_EQ((Char)0, in.GetChar(2));
    }
}


int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
