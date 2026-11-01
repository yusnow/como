//=========================================================================
// Copyright (C) 2018 The C++ Component Model(COMO) Open Source Project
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

#include "como/core/CoreUtils.h"
#include "como/io/ByteBufferFactory.h"
#include "como/io/charset/Charset.h"
#include "como/io/charset/CharsetFactory.h"
#include "como.io.charset.ICharset.h"
#include "como.io.charset.ICharsetDecoder.h"
#include "como.io.charset.ICharsetEncoder.h"
#include "como.core.IComparable.h"
#include "como.io.IBuffer.h"
#include "como.io.IByteBuffer.h"
#include "como.io.ICharBuffer.h"
#include "como.util.IIterator.h"
#include "como.util.IMap.h"
#include "como.util.ISet.h"
#include "como.util.ISortedMap.h"
#include "como.util.IServiceLoader.h"
#include "como.io.charset.spi.ICharsetProvider.h"
#include "como/util/ServiceLoader.h"
#include <como/core/Thread.h>
#include <comoobj.h>
#include <comosp.h>
#include <gtest/gtest.h>

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

using namespace como;
using como::core::CoreUtils;
using como::core::ICharSequence;
using como::core::IID_IThread;
using como::core::IThread;
using como::core::Thread;
using como::io::ByteBufferFactory;
using como::E_ILLEGAL_ARGUMENT_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::IComparable;
using como::IObject;
using como::io::charset::Charset;
using como::io::charset::CharsetFactory;
using como::io::charset::IID_ICharset;
using como::io::E_ILLEGAL_CHARSET_NAME_EXCEPTION;
using como::io::E_UNSUPPORTED_CHARSET_EXCEPTION;
using como::io::charset::spi::ICharsetProvider;
using como::io::charset::spi::IID_ICharsetProvider;
using como::util::ServiceLoader;
using como::util::IServiceLoader;
using como::util::IID_IIterator;
using como::util::E_NO_SUCH_ELEMENT_EXCEPTION;
using como::io::charset::ICharset;
using como::io::charset::ICharsetDecoder;
using como::io::charset::ICharsetEncoder;
using como::io::IByteBuffer;
using como::io::IBuffer;
using como::io::ICharBuffer;
using como::util::IIterator;
using como::util::IMap;
using como::util::ISet;
using como::util::ISortedMap;

TEST(CharsetTest, TestNonstandardCharsetName)
{
    AutoPtr<ICharset> cs;
    CharsetFactory::ForName("UTF8", cs);
    EXPECT_TRUE(cs != nullptr);
    String name;
    cs->GetName(name);
    EXPECT_STREQ("UTF-8", name.string());

    AutoPtr<ICharset> cs2;
    CharsetFactory::ForName("UTF8", cs2);
    EXPECT_TRUE(cs2 != nullptr);
}

//-------------------------------------------------------------------------
// The one name that Charset keeps on its own, without any lock held, is read
// out of a field and a reference is added to what it points at afterwards.
// While one thread is between those two steps another may write over the
// field, and writing over it lets go of what was there - which for the entry
// in that field is the last reference there is. What is asked here is whether
// a thread can be handed an entry that is already gone.
//-------------------------------------------------------------------------
static std::atomic<Integer> sRefused(0);
static std::atomic<Integer> sAnsweredWrong(0);

class Asker
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        const char* asked = mSecond ? "ISO-8859-1" : "UTF-8";
        for (Integer i = 0; i < sAsks; i++) {
            AutoPtr<ICharset> cs;
            ECode ec = CharsetFactory::ForName(asked, cs);
            if (FAILED(ec) || nullptr == cs) {
                sRefused++;
                continue;
            }
            String answered;
            cs->GetName(answered);
            if (nullptr == answered.string() ||
                    0 != strcmp(answered.string(), asked)) {
                sAnsweredWrong++;
            }
        }
        return NOERROR;
    }

    Boolean mSecond = false;
    static Integer sAsks;
};

COMO_INTERFACE_IMPL_1(Asker, Thread, IThread);

Integer Asker::sAsks = 0;

TEST(CharsetTest, WhatIsAskedOfTheOneNameItKeepsOnItsOwn)
{
    AutoPtr<ICharset> warm;
    ASSERT_EQ(NOERROR, CharsetFactory::ForName("UTF-8", warm));
    ASSERT_EQ(NOERROR, CharsetFactory::ForName("ISO-8859-1", warm));

    const Integer THREADS = 8;
    Asker::sAsks = 100000;

    AutoPtr<Asker> askers[THREADS];
    for (Integer i = 0; i < THREADS; i++) {
        askers[i] = new Asker();
        askers[i]->Constructor();
        askers[i]->mSecond = (0 == (i & 1));
    }
    for (Integer i = 0; i < THREADS; i++) {
        ASSERT_EQ(NOERROR, askers[i]->Start());
    }
    for (Integer i = 0; i < THREADS; i++) {
        askers[i]->Join(60000);
    }

    EXPECT_EQ(0, sRefused.load());
    EXPECT_EQ(0, sAnsweredWrong.load());
}

//-------------------------------------------------------------------------
// What follows is taken from the Android libcore suite:
//
//   harmony-tests/src/test/java/org/apache/harmony/tests/java/nio/charset/
//   CharsetTest.java
//
// (Apache Harmony, Apache License 2.0.) The name of the Java test method each
// case was migrated from stands above it. Two families of that class are not
// here: the ones that build a Charset of their own (the constructor, the
// aliases, and the encode/decode cases that hand the charset a null coder) and
// the ones that register a CharsetProvider - COMO has neither a way to build a
// charset from outside nor a provider to register. Both are recorded in
// docs/libcore/android_tests_migration.md.
//-------------------------------------------------------------------------

static Integer NibbleOf(Char c)
{
    if (c >= U'0' && c <= U'9') {
        return c - U'0';
    }
    if (c >= U'a' && c <= U'f') {
        return c - U'a' + 10;
    }
    return c - U'A' + 10;
}

static AutoPtr<IByteBuffer> BytesOfHex(const char* hex)
{
    Integer n = (Integer)strlen(hex) / 2;
    Array<Byte> bytes(n);
    for (Integer i = 0; i < n; i++) {
        bytes[i] = (Byte)((NibbleOf(hex[2 * i]) << 4) | NibbleOf(hex[2 * i + 1]));
    }
    AutoPtr<IByteBuffer> bb;
    ByteBufferFactory::Wrap(bytes, &bb);
    return bb;
}

static std::string HexOfBytes(IByteBuffer* bb)
{
    Integer remaining = 0;
    IBuffer::Probe(bb)->Remaining(remaining);
    std::string out;
    char pair[3];
    for (Integer i = 0; i < remaining; i++) {
        Byte b = 0;
        bb->Get(i, b);
        snprintf(pair, sizeof(pair), "%02x", (unsigned char)b);
        out += pair;
    }
    return out;
}

static AutoPtr<ICharset> CharsetNamed(const char* name)
{
    AutoPtr<ICharset> cs;
    CharsetFactory::ForName(name, cs);
    return cs;
}

static String NameOf(ICharset* cs)
{
    String name;
    if (nullptr != cs) {
        cs->GetName(name);
    }
    return name;
}

static void ExpectEncodes(const char* charsetName, const char* text, const char* expectedHex)
{
    SCOPED_TRACE(std::string("encode ") + charsetName + " \"" + text + "\"");
    AutoPtr<ICharset> cs = CharsetNamed(charsetName);
    ASSERT_TRUE(cs != nullptr);
    AutoPtr<IByteBuffer> bb;
    ASSERT_EQ(NOERROR, cs->Encode(String(text), bb));
    ASSERT_TRUE(bb != nullptr);
    EXPECT_EQ(std::string(expectedHex), HexOfBytes(bb));
}

static void ExpectDecodes(const char* charsetName, const char* expectedText, const char* bytesHex)
{
    SCOPED_TRACE(std::string("decode ") + charsetName + " " + bytesHex);
    AutoPtr<ICharset> cs = CharsetNamed(charsetName);
    ASSERT_TRUE(cs != nullptr);
    AutoPtr<IByteBuffer> bb = BytesOfHex(bytesHex);
    ASSERT_TRUE(bb != nullptr);
    AutoPtr<ICharBuffer> cb;
    ASSERT_EQ(NOERROR, cs->Decode(bb, cb));
    ASSERT_TRUE(cb != nullptr);
    String got;
    cb->ToString(got);
    EXPECT_STREQ(expectedText, got.string());
}

struct CodecRow {
    const char* mCharset;
    Boolean mEncoding;
    const char* mText;
    const char* mHex;
};

// test_UTF_16, test_UTF_16BE, test_UTF_16LE, test_x_UTF_16LE_BOM.
//
// The text is "a" followed by U+0666, which is two bytes in the charsets
// here and so tells the byte order apart from the BOM.
static const CodecRow SIXTEEN_BIT_ROWS[] = {
    // UTF-16 writes big endian with a big endian BOM, reads whatever the BOM
    // says, and reads big endian when there is no BOM.
    { "UTF-16", true, "a\u0666", "feff00610666" },
    { "UTF-16", false, "a\u0666", "feff00610666" },
    { "UTF-16", false, "a\u0666", "fffe61006606" },
    { "UTF-16", false, "a\u0666", "00610666" },
    // UTF-16BE writes big endian without a BOM; a little endian BOM is an
    // error (replaced), a big endian one is kept as U+FEFF.
    { "UTF-16BE", true, "a\u0666", "00610666" },
    { "UTF-16BE", false, "\ufffea\u0666", "fffe00610666" },
    { "UTF-16BE", false, "\ufeffa\u0666", "feff00610666" },
    { "UTF-16BE", false, "a\u0666", "00610666" },
    // UTF-16LE writes little endian without a BOM.
    { "UTF-16LE", true, "a\u0666", "61006606" },
    { "UTF-16LE", false, "\ufeffa\u0666", "fffe61006606" },
    { "UTF-16LE", false, "\ufffea\u0666", "feff61006606" },
    { "UTF-16LE", false, "a\u0666", "61006606" },
    // x-UTF-16LE-BOM writes little endian with a BOM, swallows a BOM of
    // either order (and keeps reading little endian), and reads little
    // endian when there is no BOM. What it answers for the other order's
    // BOM differs from java here, see the migration document.
    { "x-UTF-16LE-BOM", true, "a\u0666", "fffe61006606" },
    { "x-UTF-16LE-BOM", false, "a\u0666", "fffe61006606" },
    { "x-UTF-16LE-BOM", false, "a\u0666", "61006606" },
};

// test_UTF_32, test_UTF_32BE, test_UTF_32LE, test_X_UTF_32BE_BOM,
// test_X_UTF_32LE_BOM.
static const CodecRow THIRTY_TWO_BIT_ROWS[] = {
    // UTF-32 reads whatever the BOM says and reads big endian when there is
    // no BOM; what it writes, and what it does with a BOM that is not its
    // own, differs from java here, see the migration document.
    { "UTF-32", false, "a\u0666", "0000feff0000006100000666" },
    { "UTF-32", false, "a\u0666", "fffe00006100000066060000" },
    { "UTF-32", false, "a\u0666", "0000006100000666" },
    // UTF-32BE writes big endian without a BOM; a little endian BOM is an
    // error, a big endian one is swallowed.
    { "UTF-32BE", true, "a\u0666", "0000006100000666" },
    { "UTF-32BE", false, "\ufffda\u0666", "fffe00000000006100000666" },
    { "UTF-32BE", false, "a\u0666", "0000006100000666" },
    // UTF-32LE writes little endian without a BOM.
    { "UTF-32LE", true, "a\u0666", "6100000066060000" },
    { "UTF-32LE", false, "\ufffda\u0666", "0000feff6100000066060000" },
    { "UTF-32LE", false, "a\u0666", "6100000066060000" },
    // The two X-UTF-32 charsets are not here at all: ICU has no converter
    // for big endian UTF-32 with a BOM, so java's "X-UTF-32BE-BOM" and
    // "X-UTF-32LE-BOM" do not resolve. See the migration document.
};

static void AskEveryRow(const CodecRow* rows, Integer count)
{
    for (Integer i = 0; i < count; i++) {
        if (rows[i].mEncoding) {
            ExpectEncodes(rows[i].mCharset, rows[i].mText, rows[i].mHex);
        } else {
            ExpectDecodes(rows[i].mCharset, rows[i].mText, rows[i].mHex);
        }
    }
}

TEST(CharsetTest, TheSixteenBitCharsetsEncodeAndDecodeAsJavaDoes)
{
    AskEveryRow(SIXTEEN_BIT_ROWS, (Integer)(sizeof(SIXTEEN_BIT_ROWS) / sizeof(CodecRow)));
}

TEST(CharsetTest, TheThirtyTwoBitCharsetsEncodeAndDecodeAsJavaDoes)
{
    AskEveryRow(THIRTY_TWO_BIT_ROWS, (Integer)(sizeof(THIRTY_TWO_BIT_ROWS) / sizeof(CodecRow)));
}

// test_EUC_JP_replacement_character, test_SCSU_replacement_character,
// test_Shift_JIS_replacement_character: the replacement character goes both
// ways, with text on either side so that a stray replacement is caught.
TEST(CharsetTest, TheReplacementCharacterIsTheOneJavaWritesForTheseCharsets)
{
    static const CodecRow REPLACEMENT_ROWS[] = {
        { "EUC-JP", true, " \ufffd ", "20f4fe20" },
        { "EUC-JP", false, " \ufffd ", "20f4fe20" },
        { "SCSU", true, " \ufffd ", "200efffd20" },
        { "SCSU", false, " \ufffd ", "200efffd20" },
        { "Shift_JIS", true, " \ufffd ", "20fcfc20" },
        { "Shift_JIS", false, " \ufffd ", "20fcfc20" },
    };
    AskEveryRow(REPLACEMENT_ROWS,
                (Integer)(sizeof(REPLACEMENT_ROWS) / sizeof(CodecRow)));
}

// testEncode_String_Unmappable, testEncode_CharBuffer_Unmappable: the
// convenience encode replaces what the charset cannot hold, and the
// replacement of ISO-8859-1 is '?'. US-ASCII answers the same way.
TEST(CharsetTest, AnUnmappableCharIsReplacedWhenEncoding)
{
    ExpectEncodes("ISO-8859-1", "abcd\u5d14efg", "61626364" "3f" "656667");
    ExpectEncodes("US-ASCII", "abcd\u5d14efg", "61626364" "3f" "656667");
    // What the charset can hold is written unchanged, the empty text included.
    ExpectEncodes("ISO-8859-1", "abcd\u00e9efg", "61626364" "e9" "656667");
    ExpectEncodes("ISO-8859-1", "", "");
}

// test_forNameLjava_lang_String, testRequiredCharsetSupported: the six
// charsets every implementation must have, the canonical name each is
// answered by, and the aliases landing on the same object.
TEST(CharsetTest, TheRequiredNamesAndTheirAliases)
{
    static const char* CANONICAL[] = {
        "ISO-8859-1", "US-ASCII", "UTF-16", "UTF-16BE", "UTF-16LE", "UTF-8"
    };
    for (const char* name : CANONICAL) {
        AutoPtr<ICharset> cs = CharsetNamed(name);
        ASSERT_TRUE(cs != nullptr) << name;
        EXPECT_STREQ(name, NameOf(cs).string());
        Boolean supported = false;
        ASSERT_EQ(NOERROR, CharsetFactory::IsSupported(name, supported));
        EXPECT_TRUE(supported) << name;
    }

    // The alias answers the canonical name, and it is the same object the
    // canonical name answers, which is what forName promises.
    static const char* ALIASES[][2] = {
        { "ASCII", "US-ASCII" },
        { "ISO8859_1", "ISO-8859-1" },
        { "UTF8", "UTF-8" },
    };
    for (const auto& pair : ALIASES) {
        AutoPtr<ICharset> byAlias = CharsetNamed(pair[0]);
        AutoPtr<ICharset> byName = CharsetNamed(pair[1]);
        ASSERT_TRUE(byAlias != nullptr) << pair[0];
        ASSERT_TRUE(byName != nullptr) << pair[1];
        EXPECT_STREQ(pair[1], NameOf(byAlias).string());
        EXPECT_EQ(byName.Get(), byAlias.Get());
    }
}

// test_have_canonical_EUC_JP.
TEST(CharsetTest, TheCanonicalNameOfEUCJPIsEUCJP)
{
    AutoPtr<ICharset> cs = CharsetNamed("EUC-JP");
    ASSERT_TRUE(cs != nullptr);
    EXPECT_STREQ("EUC-JP", NameOf(cs).string());
}

// testIsSupported_Null, testIsSupported_EmptyString,
// testIsSupported_InvalidInitialCharacter, testIsSupported_IllegalName,
// testIsSupported_NotSupported, testForName_* - the same table asked of both
// calls, because java answers them out of the same check.
TEST(CharsetTest, AnIllegalNameIsRefusedByNameAndAnUnknownOneIsNotSupported)
{
    struct NameRow {
        const char* mName;   // nullptr stands for "not there"
        Integer mExpected;
    };
    static const NameRow ROWS[] = {
        // A name that is not there is an illegal argument, java's
        // IllegalArgumentException.
        { nullptr, E_ILLEGAL_ARGUMENT_EXCEPTION },
        // An empty name and a name that does not begin with a letter or a
        // digit are illegal names.
        { "", E_ILLEGAL_CHARSET_NAME_EXCEPTION },
        { "-123", E_ILLEGAL_CHARSET_NAME_EXCEPTION },
        { "+123", E_ILLEGAL_CHARSET_NAME_EXCEPTION },
        { ":123", E_ILLEGAL_CHARSET_NAME_EXCEPTION },
        { ".123", E_ILLEGAL_CHARSET_NAME_EXCEPTION },
        { "_123", E_ILLEGAL_CHARSET_NAME_EXCEPTION },
        // A character outside the alphabet is illegal wherever it stands.
        { "a b", E_ILLEGAL_CHARSET_NAME_EXCEPTION },
        { "a#b", E_ILLEGAL_CHARSET_NAME_EXCEPTION },
        { "a/b", E_ILLEGAL_CHARSET_NAME_EXCEPTION },
        { "\u4e2d\u6587", E_ILLEGAL_CHARSET_NAME_EXCEPTION },
        // The names ICU keeps for its own converters are not names a caller
        // may use: the comma in them is not part of a charset name, so java
        // answers IllegalCharsetNameException and so does this.
        { "UTF-16,version=1", E_ILLEGAL_CHARSET_NAME_EXCEPTION },
        { "UTF-16,version=2", E_ILLEGAL_CHARSET_NAME_EXCEPTION },
        { "UTF-32BE,version=1", E_ILLEGAL_CHARSET_NAME_EXCEPTION },
        // A legal name nothing is registered under is not an illegal name;
        // forName answers UnsupportedCharsetException, isSupported false.
        { "NoSuchCharset", E_UNSUPPORTED_CHARSET_EXCEPTION },
        { "X-NoSuchCharset", E_UNSUPPORTED_CHARSET_EXCEPTION },
    };

    for (const NameRow& row : ROWS) {
        String name = (nullptr == row.mName) ? String() : String(row.mName);
        SCOPED_TRACE(std::string("name ") + (nullptr == row.mName ? "(null)" : row.mName));

        AutoPtr<ICharset> cs;
        EXPECT_EQ(row.mExpected, CharsetFactory::ForName(name, cs));
        EXPECT_TRUE(cs == nullptr);

        Boolean supported = true;
        // A name that is not there is refused; the other three answers are
        // "false" for the legal names nothing is registered under and the
        // same refusal for the illegal ones.
        if (row.mExpected == E_UNSUPPORTED_CHARSET_EXCEPTION) {
            EXPECT_EQ(NOERROR, CharsetFactory::IsSupported(name, supported));
            EXPECT_FALSE(supported);
        } else {
            EXPECT_EQ(row.mExpected, CharsetFactory::IsSupported(name, supported));
        }
    }
}

// test_defaultCharset.
TEST(CharsetTest, TheDefaultCharsetIsUTF8)
{
    AutoPtr<ICharset> cs = CharsetFactory::GetDefaultCharset();
    ASSERT_TRUE(cs != nullptr);
    EXPECT_STREQ("UTF-8", NameOf(cs).string());
}

// testToString.
TEST(CharsetTest, WhatIsWrittenOfACharsetIsItsName)
{
    AutoPtr<ICharset> cs = CharsetNamed("UTF-16LE");
    ASSERT_TRUE(cs != nullptr);
    String desc;
    ASSERT_EQ(NOERROR, IObject::Probe(cs)->ToString(desc));
    EXPECT_STREQ("UTF-16LE", desc.string());
}

// testEquals_Normal, testEquals_DiffCharsetClass, testHashCode_DiffCharsetClass,
// testCompareTo_Normal, testCompareTo_DiffCharsetClass: two charsets are the
// same when their canonical names are, which is what equals, hashCode and the
// order all follow.
TEST(CharsetTest, TwoCharsetsOfOneNameAreTheSame)
{
    AutoPtr<ICharset> utf8 = CharsetNamed("UTF-8");
    AutoPtr<ICharset> utf8Again = CharsetNamed("UTF-8");
    AutoPtr<ICharset> ascii = CharsetNamed("US-ASCII");
    ASSERT_TRUE(utf8 != nullptr && utf8Again != nullptr && ascii != nullptr);

    EXPECT_EQ(utf8.Get(), utf8Again.Get());

    Boolean same = false;
    ASSERT_EQ(NOERROR, IObject::Probe(utf8)->Equals(utf8Again, same));
    EXPECT_TRUE(same);
    ASSERT_EQ(NOERROR, IObject::Probe(utf8)->Equals(ascii, same));
    EXPECT_FALSE(same);

    Long hash = 0, hashAgain = 0, asciiHash = 0;
    ASSERT_EQ(NOERROR, IObject::Probe(utf8)->GetHashCode(hash));
    ASSERT_EQ(NOERROR, IObject::Probe(utf8Again)->GetHashCode(hashAgain));
    ASSERT_EQ(NOERROR, IObject::Probe(ascii)->GetHashCode(asciiHash));
    EXPECT_EQ(hash, hashAgain);
    EXPECT_NE(hash, asciiHash);

    AutoPtr<IComparable> utf8Cmp = IComparable::Probe(utf8);
    AutoPtr<IComparable> asciiCmp = IComparable::Probe(ascii);
    ASSERT_TRUE(utf8Cmp != nullptr && asciiCmp != nullptr);

    Integer order = 0;
    ASSERT_EQ(NOERROR, utf8Cmp->CompareTo(utf8Again, order));
    EXPECT_EQ(0, order);
    // "US-ASCII" comes before "UTF-8" ignoring case.
    ASSERT_EQ(NOERROR, asciiCmp->CompareTo(utf8, order));
    EXPECT_LT(order, 0);
    ASSERT_EQ(NOERROR, utf8Cmp->CompareTo(ascii, order));
    EXPECT_GT(order, 0);
}

// test_allAvailableCharsets: every charset the registry names can build both
// of its coders, and answers its own name back.
TEST(CharsetTest, EveryCharsetInTheRegistryCanBuildItsCoders)
{
    AutoPtr<ISortedMap> registry;
    ASSERT_EQ(NOERROR, CharsetFactory::AvailableCharsets(registry));
    ASSERT_TRUE(registry != nullptr);
    AutoPtr<ISet> keys;
    ASSERT_EQ(NOERROR, IMap::Probe(registry)->GetKeySet(keys));
    ASSERT_TRUE(keys != nullptr);
    Integer size = 0;
    ASSERT_EQ(NOERROR, keys->GetSize(size));
    ASSERT_GT(size, 0);

    AutoPtr<IIterator> it;
    ASSERT_EQ(NOERROR, keys->GetIterator(it));
    ASSERT_TRUE(it != nullptr);
    Integer asked = 0;
    Boolean hasNext = false;
    while (it->HasNext(hasNext), hasNext) {
        AutoPtr<IInterface> key;
        ASSERT_EQ(NOERROR, it->Next(key));
        String name = CoreUtils::Unbox(ICharSequence::Probe(key));
        SCOPED_TRACE(name.string());

        AutoPtr<ICharset> cs;
        ASSERT_EQ(NOERROR, CharsetFactory::ForName(name, cs));
        ASSERT_TRUE(cs != nullptr);
        EXPECT_STREQ(name.string(), NameOf(cs).string());

        AutoPtr<ICharsetDecoder> decoder;
        EXPECT_EQ(NOERROR, cs->NewDecoder(decoder));
        EXPECT_TRUE(decoder != nullptr);

        Boolean canEncode = false;
        ASSERT_EQ(NOERROR, cs->CanEncode(canEncode));
        if (canEncode) {
            AutoPtr<ICharsetEncoder> encoder;
            EXPECT_EQ(NOERROR, cs->NewEncoder(encoder));
            EXPECT_TRUE(encoder != nullptr);
        }
        asked++;
    }
    EXPECT_EQ(size, asked);
}

// test_isRegistered: what the registry names begins with "x-" exactly when the
// charset answers that it is not registered.
TEST(CharsetTest, WhatBeginsWithAnXIsNotRegistered)
{
    AutoPtr<ISortedMap> registry;
    ASSERT_EQ(NOERROR, CharsetFactory::AvailableCharsets(registry));
    ASSERT_TRUE(registry != nullptr);
    AutoPtr<ISet> keys;
    ASSERT_EQ(NOERROR, IMap::Probe(registry)->GetKeySet(keys));
    ASSERT_TRUE(keys != nullptr);

    AutoPtr<IIterator> it;
    ASSERT_EQ(NOERROR, keys->GetIterator(it));
    ASSERT_TRUE(it != nullptr);
    Boolean hasNext = false;
    while (it->HasNext(hasNext), hasNext) {
        AutoPtr<IInterface> key;
        ASSERT_EQ(NOERROR, it->Next(key));
        String name = CoreUtils::Unbox(ICharSequence::Probe(key));
        SCOPED_TRACE(name.string());

        AutoPtr<ICharset> cs = CharsetNamed(name.string());
        ASSERT_TRUE(cs != nullptr);
        Boolean registered = false;
        ASSERT_EQ(NOERROR, cs->IsRegistered(registered));
        Boolean beginsWithX = name.StartsWith(String("x-"), 0) ||
                              name.StartsWith(String("X-"), 0);
        EXPECT_EQ(!beginsWithX, registered);
    }
}

// test_42769: the registry can be asked by many threads at once. What is
// asserted is that every one of them is answered and that what they are
// answered has the names in it - the case exists because the building of that
// map was once not safe for more than one caller.
class RegistryAsker
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        for (Integer i = 0; i < mAsks; i++) {
            AutoPtr<ISortedMap> registry;
            if (FAILED(CharsetFactory::AvailableCharsets(registry)) || nullptr == registry) {
                sRefused++;
                continue;
            }
            AutoPtr<ISet> keys;
            if (FAILED(IMap::Probe(registry)->GetKeySet(keys)) || nullptr == keys) {
                sRefused++;
                continue;
            }
            Integer size = 0;
            if (FAILED(keys->GetSize(size)) || size <= 0) {
                sRefused++;
                continue;
            }
            Boolean contains = false;
            if (FAILED(IMap::Probe(registry)->ContainsKey(
                    CoreUtils::Box(String("UTF-16LE")), contains)) || !contains) {
                sMissing++;
            }
        }
        return NOERROR;
    }

    Integer mAsks = 0;

    static std::atomic<Integer> sRefused;
    static std::atomic<Integer> sMissing;
};

COMO_INTERFACE_IMPL_1(RegistryAsker, Thread, IThread);

std::atomic<Integer> RegistryAsker::sRefused(0);
std::atomic<Integer> RegistryAsker::sMissing(0);

TEST(CharsetTest, TheRegistryCanBeAskedByManyThreadsAtOnce)
{
    const Integer THREADS = 10;
    AutoPtr<RegistryAsker> askers[THREADS];
    for (Integer i = 0; i < THREADS; i++) {
        askers[i] = new RegistryAsker();
        askers[i]->Constructor();
        askers[i]->mAsks = 20;
    }
    for (Integer i = 0; i < THREADS; i++) {
        ASSERT_EQ(NOERROR, askers[i]->Start());
    }
    for (Integer i = 0; i < THREADS; i++) {
        askers[i]->Join(120000);
    }
    EXPECT_EQ(0, RegistryAsker::sRefused.load());
    EXPECT_EQ(0, RegistryAsker::sMissing.load());
}

// testEncode_String_NullString, testEncode_CharBuffer_NullCharBuffer,
// testDecode_NullByteBuffer, testEncode_String_NullEncoder,
// testDecode_NullDecoder: a codec is asked about something that is not there.
// Java answers NullPointerException in all five; the point of asking is that
// the answer is an answer and not a dereference of nothing.
TEST(CharsetTest, NothingIsNeitherEncodedNorDecoded)
{
    AutoPtr<ICharset> cs = CharsetNamed("UTF-8");
    ASSERT_TRUE(cs != nullptr);

    AutoPtr<ICharBuffer> decoded;
    ASSERT_EQ(E_NULL_POINTER_EXCEPTION, cs->Decode(nullptr, decoded));
    EXPECT_TRUE(decoded == nullptr);

    AutoPtr<IByteBuffer> encoded;
    ASSERT_EQ(E_NULL_POINTER_EXCEPTION, cs->Encode((ICharBuffer*) nullptr, encoded));
    EXPECT_TRUE(encoded == nullptr);

    AutoPtr<IByteBuffer> fromNothing;
    String nothing;
    ASSERT_EQ(E_NULL_POINTER_EXCEPTION, cs->Encode(nothing, fromNothing));
    EXPECT_TRUE(fromNothing == nullptr);
}










// Every name a charset answers as another name of its own is that charset
// when it is asked by that name. It is what forName promises ("the same
// object for the same canonical name") and what makes a charset handed round
// by its alias the one a caller compares against. The old harmony test asks it
// of one alias pair (ASCII and US-ASCII); this asks it of every alias of the
// six charsets every implementation has.
//
// Only those six: the alias tables of ICU are not one table. "KSC_5601", for
// one, is listed as an alias of EUC-KR and is also an alias of another
// converter, and asking for it by that name answers that other one - which is
// what Android's own provider, built on the same table, does as well. What is
// asked here is the part that is a promise rather than a coincidence of the
// data.
TEST(CharsetTest, EveryAliasOfARegisteredCharsetIsThatCharset)
{
    static const char* CANONICAL[] = {
        "ISO-8859-1", "US-ASCII", "UTF-16", "UTF-16BE", "UTF-16LE", "UTF-8"
    };
    Integer asked = 0;
    for (const char* name : CANONICAL) {
        AutoPtr<ICharset> cs = CharsetNamed(name);
        ASSERT_TRUE(cs != nullptr) << name;

        AutoPtr<ISet> aliases;
        ASSERT_EQ(NOERROR, cs->GetAliases(aliases));
        ASSERT_TRUE(aliases != nullptr);
        AutoPtr<IIterator> aliasIt;
        ASSERT_EQ(NOERROR, aliases->GetIterator(aliasIt));
        ASSERT_TRUE(aliasIt != nullptr);
        Boolean hasAlias = false;
        while (aliasIt->HasNext(hasAlias), hasAlias) {
            AutoPtr<IInterface> aliasObj;
            ASSERT_EQ(NOERROR, aliasIt->Next(aliasObj));
            ICharSequence* seq = ICharSequence::Probe(aliasObj);
            ASSERT_TRUE(seq != nullptr);
            String alias = CoreUtils::Unbox(seq);
            SCOPED_TRACE(std::string("alias ") + alias.string() + " of " + name);

            AutoPtr<ICharset> byAlias;
            ASSERT_EQ(NOERROR, CharsetFactory::ForName(alias, byAlias));
            ASSERT_TRUE(byAlias != nullptr);
            EXPECT_EQ(cs.Get(), byAlias.Get());
            EXPECT_STREQ(name, NameOf(byAlias).string());
            asked++;
        }
    }
    // The six answer more than a dozen aliases between them; a table that
    // answered none would pass this without asking anything.
    EXPECT_GT(asked, 12);
}


// What was asked of an encoder and of a charset about each other. java's
// answers (JDK 17): with "UTF-8" every one of the five code points can be
// encoded; ISO-8859-1 holds 'a', U+00E9 and neither U+4E2D, U+0666 nor U+FFFF;
// US-ASCII holds 'a' only. Of the charsets, each contains itself and the
// narrower one, and the narrow one does not contain the wider: UTF-8 contains
// US-ASCII, US-ASCII does not contain UTF-8, ISO-8859-1 contains US-ASCII,
// UTF-16 contains UTF-16BE and the other way round, because both spell the
// same set of code points.
TEST(CharsetTest, WhatAnEncoderAndACharsetAreAskedAboutEachOther)
{
    struct CanRow {
        const char* mCharset;
        Boolean mHoldsA;
        Boolean mHoldsE9;
        Boolean mHolds4E2D;
        Boolean mHolds0666;
        Boolean mHoldsFFFF;
    };
    static const CanRow ROWS[] = {
        { "UTF-8",      true,  true,  true,  true,  true },
        { "ISO-8859-1", true,  true,  false, false, false },
        { "US-ASCII",   true,  false, false, false, false },
        { "UTF-16",     true,  true,  true,  true,  true },
        { "UTF-16BE",   true,  true,  true,  true,  true },
        { "UTF-32BE",   true,  true,  true,  true,  true },
    };
    static const Char WHAT[] = { U'a', (Char)0x00e9, (Char)0x4e2d, (Char)0x0666, (Char)0xffff };

    for (const CanRow& row : ROWS) {
        AutoPtr<ICharset> cs = CharsetNamed(row.mCharset);
        ASSERT_TRUE(cs != nullptr) << row.mCharset;
        AutoPtr<ICharsetEncoder> encoder;
        ASSERT_EQ(NOERROR, cs->NewEncoder(encoder));
        ASSERT_TRUE(encoder != nullptr) << row.mCharset;

        const Boolean EXPECTED[] = {
            row.mHoldsA, row.mHoldsE9, row.mHolds4E2D, row.mHolds0666, row.mHoldsFFFF
        };
        for (Integer i = 0; i < 5; i++) {
            SCOPED_TRACE(std::string(row.mCharset) + " U+" + std::to_string((int)WHAT[i]));
            Boolean canEncode = !EXPECTED[i];
            ASSERT_EQ(NOERROR, encoder->CanEncode(WHAT[i], canEncode));
            EXPECT_EQ(EXPECTED[i], canEncode);
        }

        // The same question about a whole text, and about the empty one.
        Boolean canEncode = false;
        ASSERT_EQ(NOERROR, encoder->CanEncode(
                ICharSequence::Probe(CoreUtils::Box(String("abc"))), canEncode));
        EXPECT_TRUE(canEncode) << row.mCharset;
        ASSERT_EQ(NOERROR, encoder->CanEncode(
                ICharSequence::Probe(CoreUtils::Box(String("\u4e2d"))), canEncode));
        EXPECT_EQ(row.mHolds4E2D, canEncode) << row.mCharset;
        ASSERT_EQ(NOERROR, encoder->CanEncode(
                ICharSequence::Probe(CoreUtils::Box(String(""))), canEncode));
        EXPECT_TRUE(canEncode) << row.mCharset;
    }

    struct ContainsRow {
        const char* mCharset;
        const char* mOther;
        Boolean mContains;
    };
    static const ContainsRow CONTAINS[] = {
        { "UTF-8", "US-ASCII", true },
        { "US-ASCII", "UTF-8", false },
        { "ISO-8859-1", "US-ASCII", true },
        { "UTF-16", "UTF-16BE", true },
        { "UTF-16BE", "UTF-16", true },
        { "UTF-8", "UTF-8", true },
    };
    for (const ContainsRow& row : CONTAINS) {
        AutoPtr<ICharset> cs = CharsetNamed(row.mCharset);
        AutoPtr<ICharset> other = CharsetNamed(row.mOther);
        ASSERT_TRUE(cs != nullptr && other != nullptr);
        Boolean contains = !row.mContains;
        SCOPED_TRACE(std::string(row.mCharset) + " contains " + row.mOther);
        ASSERT_EQ(NOERROR, cs->Contains(other, contains));
        EXPECT_EQ(row.mContains, contains);
    }
}

//-------------------------------------------------------------------------
// The mock charset family of the Android suite's CharsetTest: the tests that
// build a Charset of their own, which the real charsets of this process cannot
// stand in for (their names and aliases come from ICU, and their coders can
// always be built). The Java test derives MockCharset from Charset; this does
// the same, holding the two things a caller of the base class has to answer
// itself: the coders, and what it contains.
//
//   harmony-tests/src/test/java/org/apache/harmony/tests/java/nio/charset/
//   CharsetTest.java (Apache Harmony, Apache License 2.0)
//-------------------------------------------------------------------------

namespace {

/**
 * A charset whose name and aliases are its own, whose coders are whatever it is
 * told to answer (nothing, by default), and which contains itself and nothing
 * else.
 */
class MockCharset
    : public Charset
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ const String& canonicalName,
        /* [in] */ const Array<String>& aliases)
    {
        return Charset::Constructor(canonicalName, aliases);
    }

    ECode NewDecoder(
        /* [out] */ AutoPtr<ICharsetDecoder>& decoder) override
    {
        decoder = mDecoder;
        return NOERROR;
    }

    ECode NewEncoder(
        /* [out] */ AutoPtr<ICharsetEncoder>& encoder) override
    {
        encoder = mEncoder;
        return NOERROR;
    }

    ECode Contains(
        /* [in] */ ICharset* cs,
        /* [out] */ Boolean& contains) override
    {
        contains = (cs == (ICharset*)this);
        return NOERROR;
    }

    AutoPtr<ICharsetDecoder> mDecoder;
    AutoPtr<ICharsetEncoder> mEncoder;
};

COMO_INTERFACE_IMPL_1(MockCharset, Charset, ICharset);

AutoPtr<MockCharset> Mock(const char* name, const Array<String>& aliases = Array<String>())
{
    AutoPtr<MockCharset> mock = new MockCharset();
    if (FAILED(mock->Constructor(String(name), aliases))) {
        return nullptr;
    }
    return mock;
}

/** The aliases of a charset, as the strings they are. */
std::string AliasesOf(ICharset* cs)
{
    AutoPtr<ISet> aliases;
    if (nullptr == cs || FAILED(cs->GetAliases(aliases)) || nullptr == aliases) {
        return "<none>";
    }
    AutoPtr<IIterator> it;
    if (FAILED(aliases->GetIterator(it)) || nullptr == it) {
        return "<none>";
    }
    std::string out;
    Boolean hasNext = false;
    while (it->HasNext(hasNext), hasNext) {
        AutoPtr<IInterface> element;
        it->Next(element);
        String alias = CoreUtils::Unbox(ICharSequence::Probe(element));
        out += std::string(alias.string()) + ";";
    }
    return out;
}

Integer AliasCountOf(ICharset* cs)
{
    AutoPtr<ISet> aliases;
    if (nullptr == cs || FAILED(cs->GetAliases(aliases)) || nullptr == aliases) {
        return -1;
    }
    Integer size = -1;
    aliases->GetSize(size);
    return size;
}


/** An iterator over the one charset a provider of the tests supplies. */
class OneCharsetIterator
    : public SyncObject
    , public IIterator
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ ICharset* cs)
    {
        mCharset = cs;
        mAt = 0;
        return NOERROR;
    }

    ECode HasNext(
        /* [out] */ Boolean& hasNext) override
    {
        hasNext = (mAt < 1);
        return NOERROR;
    }

    ECode Next(
        /* [out] */ AutoPtr<IInterface>& item) override
    {
        if (mAt >= 1) {
            item = nullptr;
            return E_NO_SUCH_ELEMENT_EXCEPTION;
        }
        mAt++;
        item = mCharset;
        return NOERROR;
    }

    ECode Remove() override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

private:
    AutoPtr<ICharset> mCharset;
    Integer mAt = 0;
};

/**
 * A provider of the tests, written from java's CharsetProvider contract: it
 * offers the one charset it was made with, answers by that name or any of its
 * aliases without regard to case, answers nothing for the names it does not
 * know, and answers the same instance every time - which is what the lookup
 * caches and what a caller can compare against.
 *
 * asksWhileAsked makes it ask the lookup for its own name from inside its own
 * answer, which is the recursion java guards with a thread local: the nested
 * ask must come back without consulting providers again.
 */
class MockProvider
    : public SyncObject
    , public ICharsetProvider
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ const String& canonicalName,
        /* [in] */ const Array<String>& aliases,
        /* [in] */ Boolean asksWhileAsked = false)
    {
        mAsksWhileAsked = asksWhileAsked;
        AutoPtr<MockCharset> cs = new MockCharset();
        ECode ec = cs->Constructor(canonicalName, aliases);
        if (FAILED(ec)) {
            return ec;
        }
        mCharset = cs;
        mName = canonicalName;
        if (mAsksWhileAsked) {
            AutoPtr<ICharset> again;
            mNestedAnswer = CharsetFactory::ForName(canonicalName, again);
            mNestedFound = (again != nullptr);
        }
        return NOERROR;
    }

    ECode Charsets(
        /* [out] */ AutoPtr<IIterator>& it) override
    {
        AutoPtr<OneCharsetIterator> one = new OneCharsetIterator();
        one->Constructor(mCharset.Get());
        it = one;
        return NOERROR;
    }

    ECode CharsetForName(
        /* [in] */ const String& charsetName,
        /* [out] */ AutoPtr<ICharset>& cs) override
    {
        if (mAsksWhileAsked) {
            AutoPtr<ICharset> again;
            mNestedAnswer = CharsetFactory::ForName(mName, again);
            mNestedFound = (again != nullptr);
        }
        cs = nullptr;
        String canonicalName;
        mCharset->GetName(canonicalName);
        if (charsetName.EqualsIgnoreCase(canonicalName)) {
            cs = mCharset;
            return NOERROR;
        }
        AutoPtr<ISet> aliases;
        mCharset->GetAliases(aliases);
        if (aliases != nullptr) {
            AutoPtr<IIterator> it;
            if (SUCCEEDED(aliases->GetIterator(it)) && it != nullptr) {
                Boolean hasNext = false;
                while (it->HasNext(hasNext), hasNext) {
                    AutoPtr<IInterface> element;
                    it->Next(element);
                    String alias = CoreUtils::Unbox(ICharSequence::Probe(element));
                    if (charsetName.EqualsIgnoreCase(alias)) {
                        cs = mCharset;
                        return NOERROR;
                    }
                }
            }
        }
        return NOERROR;
    }

    AutoPtr<ICharset> mCharset;
    ECode mNestedAnswer = NOERROR;
    Boolean mNestedFound = false;

private:
    Boolean mAsksWhileAsked = false;
    String mName;
};

COMO_INTERFACE_IMPL_1(MockProvider, SyncObject, ICharsetProvider);
COMO_INTERFACE_IMPL_1(OneCharsetIterator, SyncObject, IIterator);

/** Offers a provider for as long as the holder lives, and takes it back after,
 * so that one case's provider is not the next one's. */
class AnOffering
{
public:
    AnOffering(
        /* [in] */ ICharsetProvider* provider)
    {
        mProvider = provider;
        ServiceLoader::AddService(IID_ICharsetProvider, provider);
    }

    ~AnOffering()
    {
        ServiceLoader::RemoveService(IID_ICharsetProvider, mProvider.Get());
    }

private:
    AutoPtr<ICharsetProvider> mProvider;
};

} // anonymous namespace

// testConstructor_Normal, testConstructor_NullAliases, testConstructor_NoAliases:
// a charset of one's own answers the name it was given, and the aliases it was
// given and no others - the canonical name is not one of them.
TEST(CharsetTest, ACharsetOfOnesOwnAnswersItsNameAndItsAliases)
{
    Array<String> oneAlias(1);
    oneAlias[0] = String("mock");
    AutoPtr<MockCharset> mock = Mock("mockChar", oneAlias);
    ASSERT_TRUE(mock != nullptr);

    String name;
    ASSERT_EQ(NOERROR, mock->GetName(name));
    EXPECT_STREQ("mockChar", name.string());

    String displayName;
    ASSERT_EQ(NOERROR, mock->GetDisplayName(displayName));
    EXPECT_STREQ("mockChar", displayName.string());
    // A locale that is not there does not change the answer.
    ASSERT_EQ(NOERROR, mock->GetDisplayName((ILocale*)nullptr, displayName));
    EXPECT_STREQ("mockChar", displayName.string());

    EXPECT_EQ(std::string("mock;"), AliasesOf(mock));
    EXPECT_EQ(1, AliasCountOf(mock));

    // No aliases given and no aliases at all are the same answer.
    AutoPtr<MockCharset> none = Mock("mockChar");
    ASSERT_TRUE(none != nullptr);
    EXPECT_EQ(0, AliasCountOf(none));
    AutoPtr<MockCharset> empty = Mock("mockChar", Array<String>(0));
    ASSERT_TRUE(empty != nullptr);
    EXPECT_EQ(0, AliasCountOf(empty));
}

// testConstructor_EmptyCanonicalName, testConstructor_IllegalCanonicalName_Initial,
// testConstructor_IllegalCanonicalName_Middle, testConstructor_EmptyAliases,
// testConstructor_IllegalAliases_*: a name that is not a charset name is
// refused. java answers IllegalCharsetNameException for each of these.
TEST(CharsetTest, ANameThatIsNotACharsetNameIsRefused)
{
    static const char* ILLEGAL_NAMES[] = {
        "", "-123", "+123", ":123", ".123", "_123", "1%%23", "1//23", "a b", "\u4e2d",
    };
    for (const char* name : ILLEGAL_NAMES) {
        SCOPED_TRACE(name);
        AutoPtr<MockCharset> mock = new MockCharset();
        EXPECT_EQ(E_ILLEGAL_CHARSET_NAME_EXCEPTION,
                  mock->Constructor(String(name), Array<String>()));
    }

    // The same question for an alias, wherever it stands in the array.
    static const char* ILLEGAL_ALIASES[] = { "", "-a", "a b", "1//23" };
    for (const char* alias : ILLEGAL_ALIASES) {
        SCOPED_TRACE(alias);
        Array<String> aliases(2);
        aliases[0] = String("good");
        aliases[1] = String(alias);
        AutoPtr<MockCharset> mock = new MockCharset();
        EXPECT_EQ(E_ILLEGAL_CHARSET_NAME_EXCEPTION,
                  mock->Constructor(String("mockChar"), aliases));
    }

    // Nothing is not a name either: java answers NullPointerException, and this
    // one answers the refusal it has for a name that names nothing (there is
    // one exception for both here, which is the one difference this group
    // keeps; see the migration document).
    AutoPtr<MockCharset> mock = new MockCharset();
    EXPECT_EQ(E_ILLEGAL_CHARSET_NAME_EXCEPTION,
              mock->Constructor(String(), Array<String>()));
}

// testAliases_Multiple, testAliases_Duplicate: the aliases are a set, so a name
// given twice is there once, and the order they were given in is not kept.
TEST(CharsetTest, TheAliasesAreASetOfTheNamesGiven)
{
    Array<String> aliases(7);
    aliases[0] = String("mockChar");
    aliases[1] = String("mock");
    aliases[2] = String("mockCharLong");
    aliases[3] = String("mock");
    aliases[4] = String("mockChar");
    aliases[5] = String("mock");
    aliases[6] = String("mock2");
    AutoPtr<MockCharset> mock = Mock("mockChar", aliases);
    ASSERT_TRUE(mock != nullptr);

    // Four of the seven are new names; the canonical name may be among them,
    // as it is among the ones given here.
    EXPECT_EQ(4, AliasCountOf(mock));
    AutoPtr<ISet> set;
    ASSERT_EQ(NOERROR, mock->GetAliases(set));
    ASSERT_TRUE(set != nullptr);
    static const char* EXPECTED[] = { "mockChar", "mock", "mockCharLong", "mock2" };
    for (const char* alias : EXPECTED) {
        Boolean contains = false;
        SCOPED_TRACE(alias);
        ASSERT_EQ(NOERROR, set->Contains(CoreUtils::Box(String(alias)), contains));
        EXPECT_TRUE(contains);
    }

    // The set is not one a caller may change: java answers
    // UnsupportedOperationException for clear, and this the refusal it has for
    // an operation a collection does not take.
    AutoPtr<ISet> again;
    ASSERT_EQ(NOERROR, mock->GetAliases(again));
    ASSERT_TRUE(again != nullptr);
    EXPECT_TRUE(FAILED(again->Clear())) << "the set of aliases let itself be emptied";
    Integer size = -1;
    ASSERT_EQ(NOERROR, again->GetSize(size));
    EXPECT_EQ(4, size);
}

// testCanEncode, testIsRegistered of the mock: what the base class answers
// without the coders being asked.
TEST(CharsetTest, WhatTheBaseClassAnswersOnItsOwn)
{
    AutoPtr<MockCharset> mock = Mock("mock");
    ASSERT_TRUE(mock != nullptr);

    Boolean registered = false;
    ASSERT_EQ(NOERROR, mock->IsRegistered(registered));
    EXPECT_TRUE(registered);

    Boolean canEncode = false;
    ASSERT_EQ(NOERROR, mock->CanEncode(canEncode));
    EXPECT_TRUE(canEncode);
}

// testEncode_String_NullEncoder, testDecode_NullDecoder: a charset whose coders
// are not there is refused at the two convenience calls rather than read
// through - java raises NullPointerException, and this answers the refusal it
// has for a coder that is not there.
TEST(CharsetTest, ACharsetWithoutCodersIsRefusedAtTheConvenienceCalls)
{
    AutoPtr<MockCharset> mock = Mock("mock");
    ASSERT_TRUE(mock != nullptr);

    AutoPtr<ICharBuffer> chars;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, mock->Decode(BytesOfHex("616263"), chars));
    EXPECT_TRUE(chars == nullptr);

    AutoPtr<IByteBuffer> encoded;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, mock->Encode(String("abc"), encoded));
    EXPECT_TRUE(encoded == nullptr);
}

// testEquals_Null, testEquals_NonCharsetObject, testCompareTo_Null: what a
// charset answers when what it is compared with is not a charset.
// testIsRegistered: a charset built by hand - not one the registry knows -
// answers the same rule, which is the one ojluni writes: a name that begins
// with "X-" or "x-" is not registered, whatever else is true of it. The
// harmony test asks this of a mock; so does this one.
TEST(CharsetTest, ASupplierBuiltByHandAnswersTheNameRuleToo)
{
    AutoPtr<MockCharset> mock = new MockCharset();
    ASSERT_EQ(NOERROR, mock->Constructor("mock", Array<String>()));
    Boolean registered = false;
    ASSERT_EQ(NOERROR, mock->IsRegistered(registered));
    EXPECT_TRUE(registered);

    AutoPtr<MockCharset> upper = new MockCharset();
    ASSERT_EQ(NOERROR, upper->Constructor("X-mock", Array<String>()));
    ASSERT_EQ(NOERROR, upper->IsRegistered(registered));
    EXPECT_FALSE(registered);

    AutoPtr<MockCharset> lower = new MockCharset();
    ASSERT_EQ(NOERROR, lower->Constructor("x-mock", Array<String>()));
    ASSERT_EQ(NOERROR, lower->IsRegistered(registered));
    EXPECT_FALSE(registered);

    // A name that merely holds the letter elsewhere is registered.
    AutoPtr<MockCharset> inside = new MockCharset();
    ASSERT_EQ(NOERROR, inside->Constructor("moxk", Array<String>()));
    ASSERT_EQ(NOERROR, inside->IsRegistered(registered));
    EXPECT_TRUE(registered);
}

// The harmony *NormalProvider family: a provider registered with the tree is
// consulted by the lookup, is listed by the table of all, cannot shadow what
// the platform itself supplies, and is not asked again from inside its own
// answer. java finds providers through ServiceLoader; this tree offers them
// with ServiceLoader::AddService, which is what that discovery stands for.
TEST(CharsetTest, AProviderOfOnesOwnSuppliesTheLookup)
{
    AutoPtr<MockProvider> provider = new MockProvider();
    ASSERT_EQ(NOERROR, provider->Constructor("mockCharset10",
            Array<String>{"MockCharset11", "MockCharset12"}));
    AnOffering offered(provider.Get());

    Boolean supported = false;
    ASSERT_EQ(NOERROR, CharsetFactory::IsSupported("mockCharset10", supported));
    EXPECT_TRUE(supported);
    ASSERT_EQ(NOERROR, CharsetFactory::IsSupported("MOCKCHARSET10", supported));
    EXPECT_TRUE(supported);
    ASSERT_EQ(NOERROR, CharsetFactory::IsSupported("MockCharset11", supported));
    EXPECT_TRUE(supported);
    ASSERT_EQ(NOERROR, CharsetFactory::IsSupported("mockCharset99", supported));
    EXPECT_FALSE(supported);

    // Every spelling of a name this provider supplies is answered with the
    // one instance it holds.
    AutoPtr<ICharset> byCanonical;
    ASSERT_EQ(NOERROR, CharsetFactory::ForName("mockCharset10", byCanonical));
    ASSERT_TRUE(byCanonical != nullptr);
    String name;
    ASSERT_EQ(NOERROR, byCanonical->GetName(name));
    EXPECT_STREQ("mockCharset10", name.string());
    AutoPtr<ICharset> byUpper;
    ASSERT_EQ(NOERROR, CharsetFactory::ForName("MOCKCHARSET10", byUpper));
    EXPECT_EQ(byCanonical.Get(), byUpper.Get());
    AutoPtr<ICharset> byAlias;
    ASSERT_EQ(NOERROR, CharsetFactory::ForName("MockCharset12", byAlias));
    EXPECT_EQ(byCanonical.Get(), byAlias.Get());

    // A name it does not know is not a charset of this process.
    AutoPtr<ICharset> none;
    EXPECT_EQ(E_UNSUPPORTED_CHARSET_EXCEPTION,
            CharsetFactory::ForName("mockCharset99", none));
}

TEST(CharsetTest, AProviderOfOnesOwnIsInTheTableOfAll)
{
    AutoPtr<MockProvider> provider = new MockProvider();
    ASSERT_EQ(NOERROR, provider->Constructor("mockCharset10",
            Array<String>{"MockCharset11"}));
    AnOffering offered(provider.Get());

    AutoPtr<ISortedMap> all;
    ASSERT_EQ(NOERROR, CharsetFactory::AvailableCharsets(all));
    ASSERT_TRUE(all != nullptr);
    Boolean contains = false;
    ASSERT_EQ(NOERROR, IMap::Probe(all)->ContainsKey(
            CoreUtils::Box(String("mockCharset10")), contains));
    EXPECT_TRUE(contains);
    // The table is read without regard to case, as java's is.
    ASSERT_EQ(NOERROR, IMap::Probe(all)->ContainsKey(
            CoreUtils::Box(String("MOCKCHARSET10")), contains));
    EXPECT_TRUE(contains);
    AutoPtr<IInterface> value;
    ASSERT_EQ(NOERROR, IMap::Probe(all)->Get(
            CoreUtils::Box(String("mockCharset10")), value));
    EXPECT_EQ(provider->mCharset.Get(), value.Get());
}

TEST(CharsetTest, AProviderCannotShadowWhatThePlatformItselfSupplies)
{
    AutoPtr<MockProvider> provider = new MockProvider();
    ASSERT_EQ(NOERROR, provider->Constructor("us-ascii", Array<String>()));
    AnOffering offered(provider.Get());

    AutoPtr<ICharset> found;
    ASSERT_EQ(NOERROR, CharsetFactory::ForName("us-ascii", found));
    ASSERT_TRUE(found != nullptr);
    String name;
    ASSERT_EQ(NOERROR, found->GetName(name));
    EXPECT_STREQ("US-ASCII", name.string());
    EXPECT_NE(provider->mCharset.Get(), found.Get());

    AutoPtr<ISortedMap> all;
    ASSERT_EQ(NOERROR, CharsetFactory::AvailableCharsets(all));
    AutoPtr<IInterface> value;
    ASSERT_EQ(NOERROR, IMap::Probe(all)->Get(
            CoreUtils::Box(String("us-ascii")), value));
    ASSERT_TRUE(value != nullptr);
    AutoPtr<ICharset> inTable = ICharset::Probe(value);
    ASSERT_TRUE(inTable != nullptr);
    ASSERT_EQ(NOERROR, inTable->GetName(name));
    EXPECT_STREQ("US-ASCII", name.string());
}

TEST(CharsetTest, AProviderThatAsksAgainWhileItIsAskedIsNotAskedAgain)
{
    AutoPtr<MockProvider> provider = new MockProvider();
    ASSERT_EQ(NOERROR, provider->Constructor("recursiveMock", Array<String>(), true));
    AnOffering offered(provider.Get());

    // The nested ask made by the provider itself came back without being
    // answered by the provider again: java guards that with a thread local,
    // and the answer there is what the lookup says when providers are not
    // consulted - no charset under that name from the platform's own list.
    EXPECT_EQ(E_UNSUPPORTED_CHARSET_EXCEPTION, provider->mNestedAnswer);
    EXPECT_FALSE(provider->mNestedFound);

    AutoPtr<ICharset> found;
    ASSERT_EQ(NOERROR, CharsetFactory::ForName("recursiveMock", found));
    ASSERT_TRUE(found != nullptr);
    String name;
    ASSERT_EQ(NOERROR, found->GetName(name));
    EXPECT_STREQ("recursiveMock", name.string());
}

TEST(CharsetTest, WhatACharsetSaysWhenItIsComparedWithSomethingElse)
{
    AutoPtr<MockCharset> mock = Mock("mock");
    ASSERT_TRUE(mock != nullptr);

    IObject* asObject = IObject::Probe((ICharset*)mock.Get());
    Boolean same = true;
    ASSERT_EQ(NOERROR, asObject->Equals(nullptr, same));
    EXPECT_FALSE(same);

    AutoPtr<IInterface> notACharset = CoreUtils::Box(String("mock"));
    ASSERT_EQ(NOERROR, asObject->Equals(notACharset, same));
    EXPECT_FALSE(same);

    Integer order = 0;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, mock->CompareTo(nullptr, order));

    // Two charsets of the same name are the same, whichever object they are.
    Array<String> aliases;
    AutoPtr<MockCharset> other = Mock("mock", aliases);
    ASSERT_TRUE(other != nullptr);
    ICharset* otherCharset = other;
    ASSERT_EQ(NOERROR, asObject->Equals((IInterface*)otherCharset, same));
    EXPECT_TRUE(same);
    ASSERT_EQ(NOERROR, mock->CompareTo((IInterface*)otherCharset, order));
    EXPECT_EQ(0, order);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
