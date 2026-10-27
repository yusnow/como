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

#include "como/io/InputStream.h"
#include "como/io/OutputStream.h"
#include "como/util/Base64.h"
#include <comosp.h>
#include <cstdlib>
#include <gtest/gtest.h>
#include <string.h>

using namespace como;
using como::util::Base64;
using como::util::IBase64Decoder;
using como::util::IBase64Encoder;

namespace {

// The test vectors of RFC 4648 section 10.
const char* PLAIN[] = { "", "f", "fo", "foo", "foob", "fooba", "foobar" };
const char* CODED[] = { "", "Zg==", "Zm8=", "Zm9v", "Zm9vYg==", "Zm9vYmE=", "Zm9vYmFy" };

Array<Byte> Bytes(
    /* [in] */ const char* text)
{
    Integer length = (Integer)strlen(text);
    Array<Byte> bytes(length);
    for (Integer i = 0;  i < length;  i++) {
        bytes[i] = (Byte)text[i];
    }
    return bytes;
}

String Ascii(
    /* [in] */ const Array<Byte>& bytes)
{
    Integer length = (Integer)bytes.GetLength();
    if (length == 0) {
        return String("");
    }
    Array<Char> chars(length);
    for (Integer i = 0;  i < length;  i++) {
        chars[i] = (Char)(bytes[i] & 0xff);
    }
    return String(chars, 0, length);
}

/**
 * Collects everything written to it, so Encoder::Wrap can be exercised without
 * a coclass and the metadata registry. Only Write(Integer) is pure virtual,
 * OutputStream supplies flush and close.
 */
class ArrayOutputStream
    : public io::OutputStream
{
public:
    ECode Write(
        /* [in] */ Integer byte) override
    {
        Ensure(1);
        mData[mCount++] = (Byte)(byte & 0xff);
        return NOERROR;
    }

    ECode Write(
        /* [in] */ const Array<Byte>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer size) override
    {
        Ensure(size);
        for (Integer i = 0;  i < size;  i++) {
            mData[mCount++] = buffer[offset + i];
        }
        return NOERROR;
    }

    ECode Close() override
    {
        mClosed = true;
        return NOERROR;
    }

    Boolean IsClosed() const
    {
        return mClosed;
    }

    Array<Byte> Data() const
    {
        Array<Byte> copy(mCount);
        for (Integer i = 0;  i < mCount;  i++) {
            copy[i] = mData[i];
        }
        return copy;
    }

private:
    void Ensure(
        /* [in] */ Integer extra)
    {
        Integer needed = mCount + extra;
        if (needed <= (Integer)mData.GetLength()) {
            return;
        }
        Integer capacity = (Integer)mData.GetLength() * 2;
        if (capacity < needed) {
            capacity = needed;
        }
        Array<Byte> bigger(capacity);
        for (Integer i = 0;  i < mCount;  i++) {
            bigger[i] = mData[i];
        }
        mData = bigger;
    }

    Array<Byte> mData = Array<Byte>(64);
    Integer mCount = 0;
    Boolean mClosed = false;
};

/**
 * Feeds a fixed byte array, so Decoder::Wrap can be exercised without touching
 * the file system. Read(Integer) is the only pure virtual one.
 */
class ArrayInputStream
    : public io::InputStream
{
public:
    inline ArrayInputStream(
        /* [in] */ const Array<Byte>& data)
        : mData(data)
        , mPos(0)
    {}

    ECode Read(
        /* [out] */ Integer& value) override
    {
        if (mPos >= (Integer)mData.GetLength()) {
            value = -1;
            return NOERROR;
        }
        value = (Integer)mData[mPos++] & 0xff;
        return NOERROR;
    }

    ECode Read(
        /* [out] */ Array<Byte>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer size,
        /* [out] */ Integer& number) override
    {
        Integer remaining = (Integer)mData.GetLength() - mPos;
        if (remaining <= 0) {
            number = -1;
            return NOERROR;
        }
        Integer n = (size < remaining) ? size : remaining;
        for (Integer i = 0;  i < n;  i++) {
            buffer[offset + i] = mData[mPos + i];
        }
        mPos += n;
        number = n;
        return NOERROR;
    }

private:
    Array<Byte> mData;
    Integer mPos;
};

} // namespace

TEST(Base64Test, Rfc4648Basic)
{
    AutoPtr<IBase64Encoder> encoder = Base64::GetEncoder();
    AutoPtr<IBase64Decoder> decoder = Base64::GetDecoder();

    for (Integer i = 0;  i < 7;  i++) {
        String encoded;
        ASSERT_TRUE(SUCCEEDED(encoder->EncodeToString(Bytes(PLAIN[i]), encoded)));
        EXPECT_EQ((Integer)strlen(CODED[i]), encoded.GetLength());
        EXPECT_STREQ(CODED[i], encoded.string());

        Array<Byte> decoded;
        ASSERT_TRUE(SUCCEEDED(decoder->Decode(String(CODED[i]), decoded)));
        ASSERT_EQ((Long)strlen(PLAIN[i]), decoded.GetLength());
        EXPECT_STREQ(PLAIN[i], Ascii(decoded).string());
    }
}

TEST(Base64Test, UrlSafeAlphabet)
{
    // 0xFB 0xFF 0xBF uses both characters that differ between the two
    // alphabets, '+' and '/' become '-' and '_'.
    Array<Byte> data(3);
    data[0] = (Byte)0xfb;
    data[1] = (Byte)0xff;
    data[2] = (Byte)0xbf;

    String basic, url;
    ASSERT_TRUE(SUCCEEDED(Base64::GetEncoder()->EncodeToString(data, basic)));
    ASSERT_TRUE(SUCCEEDED(Base64::GetUrlEncoder()->EncodeToString(data, url)));
    EXPECT_STREQ("+/+/", basic.string());
    EXPECT_STREQ("-_-_", url.string());

    Array<Byte> decoded;
    ASSERT_TRUE(SUCCEEDED(Base64::GetUrlDecoder()->Decode(url, decoded)));
    ASSERT_EQ(3L, decoded.GetLength());
    EXPECT_EQ((Byte)0xfb, decoded[0]);
    EXPECT_EQ((Byte)0xff, decoded[1]);
    EXPECT_EQ((Byte)0xbf, decoded[2]);
}

TEST(Base64Test, WithoutPadding)
{
    AutoPtr<IBase64Encoder> encoder;
    ASSERT_TRUE(SUCCEEDED(Base64::GetEncoder()->WithoutPadding(encoder)));

    String encoded;
    ASSERT_TRUE(SUCCEEDED(encoder->EncodeToString(Bytes("foob"), encoded)));
    EXPECT_STREQ("Zm9vYg", encoded.string());

    // An encoder that already omits padding is handed back unchanged.
    AutoPtr<IBase64Encoder> again;
    ASSERT_TRUE(SUCCEEDED(encoder->WithoutPadding(again)));
    EXPECT_EQ(encoder.Get(), again.Get());
}

TEST(Base64Test, MimeLineWrapping)
{
    // 60 zero bytes become 80 base64 characters: 76, CRLF, then 4.
    Array<Byte> data(60);
    for (Integer i = 0;  i < 60;  i++) {
        data[i] = 0;
    }

    String encoded;
    ASSERT_TRUE(SUCCEEDED(Base64::GetMimeEncoder()->EncodeToString(data, encoded)));
    EXPECT_EQ(82, encoded.GetLength());

    Array<Char> chars(82);
    for (Integer i = 0;  i < 76;  i++) {
        chars[i] = 'A';
    }
    chars[76] = '\r';
    chars[77] = '\n';
    for (Integer i = 78;  i < 82;  i++) {
        chars[i] = 'A';
    }
    String expected(chars, 0, 82);
    EXPECT_STREQ(expected.string(), encoded.string());

    // The MIME decoder skips the line separators.
    Array<Byte> decoded;
    ASSERT_TRUE(SUCCEEDED(Base64::GetMimeDecoder()->Decode(encoded, decoded)));
    ASSERT_EQ(60L, decoded.GetLength());
    for (Integer i = 0;  i < 60;  i++) {
        EXPECT_EQ(0, (Integer)decoded[i]);
    }
}

TEST(Base64Test, WrapOutputStream)
{
    AutoPtr<ArrayOutputStream> sink = new ArrayOutputStream();
    AutoPtr<io::IOutputStream> wrapped;
    ASSERT_TRUE(SUCCEEDED(Base64::GetEncoder()->Wrap(
            (io::IOutputStream*)sink.Get(), wrapped)));

    // "foobar" split across writes, so the leftover byte state machine is
    // walked through all of its cases.
    ASSERT_TRUE(SUCCEEDED(wrapped->Write((Integer)'f')));
    ASSERT_TRUE(SUCCEEDED(wrapped->Write(Bytes("oob"))));
    Array<Byte> rest = Bytes("ar");
    ASSERT_TRUE(SUCCEEDED(wrapped->Write(rest, 0, 2)));
    ASSERT_TRUE(SUCCEEDED(wrapped->Close()));

    EXPECT_STREQ("Zm9vYmFy", Ascii(sink->Data()).string());
    EXPECT_TRUE(sink->IsClosed());
}

TEST(Base64Test, WrapOutputStreamPadding)
{
    // A single byte leaves one leftover, closed with two characters and two
    // padding bytes, like java.util.Base64.EncOutputStream.
    {
        AutoPtr<ArrayOutputStream> sink = new ArrayOutputStream();
        AutoPtr<io::IOutputStream> wrapped;
        ASSERT_TRUE(SUCCEEDED(Base64::GetEncoder()->Wrap(
                (io::IOutputStream*)sink.Get(), wrapped)));
        ASSERT_TRUE(SUCCEEDED(wrapped->Write(Bytes("f"))));
        ASSERT_TRUE(SUCCEEDED(wrapped->Close()));
        EXPECT_STREQ("Zg==", Ascii(sink->Data()).string());
    }

    // Two bytes leave two leftovers, closed with three characters and one
    // padding byte.
    {
        AutoPtr<ArrayOutputStream> sink = new ArrayOutputStream();
        AutoPtr<io::IOutputStream> wrapped;
        ASSERT_TRUE(SUCCEEDED(Base64::GetEncoder()->Wrap(
                (io::IOutputStream*)sink.Get(), wrapped)));
        ASSERT_TRUE(SUCCEEDED(wrapped->Write((Integer)'f')));
        ASSERT_TRUE(SUCCEEDED(wrapped->Write((Integer)'o')));
        ASSERT_TRUE(SUCCEEDED(wrapped->Close()));
        EXPECT_STREQ("Zm8=", Ascii(sink->Data()).string());
    }

    // WithoutPadding drops both padding bytes.
    {
        AutoPtr<IBase64Encoder> encoder;
        ASSERT_TRUE(SUCCEEDED(Base64::GetEncoder()->WithoutPadding(encoder)));

        AutoPtr<ArrayOutputStream> sink = new ArrayOutputStream();
        AutoPtr<io::IOutputStream> wrapped;
        ASSERT_TRUE(SUCCEEDED(encoder->Wrap(
                (io::IOutputStream*)sink.Get(), wrapped)));
        ASSERT_TRUE(SUCCEEDED(wrapped->Write(Bytes("f"))));
        ASSERT_TRUE(SUCCEEDED(wrapped->Close()));
        EXPECT_STREQ("Zg", Ascii(sink->Data()).string());
    }
}

TEST(Base64Test, WrapOutputStreamMimeLineWrapping)
{
    // 60 zero bytes become 80 base64 characters, wrapped at 76 with CRLF.
    Array<Byte> data(60);
    for (Integer i = 0;  i < 60;  i++) {
        data[i] = 0;
    }

    AutoPtr<ArrayOutputStream> sink = new ArrayOutputStream();
    AutoPtr<io::IOutputStream> wrapped;
    ASSERT_TRUE(SUCCEEDED(Base64::GetMimeEncoder()->Wrap(
            (io::IOutputStream*)sink.Get(), wrapped)));
    ASSERT_TRUE(SUCCEEDED(wrapped->Write(data)));
    ASSERT_TRUE(SUCCEEDED(wrapped->Close()));

    EXPECT_EQ(82, (Integer)sink->Data().GetLength());
    String encoded = Ascii(sink->Data());
    EXPECT_EQ((Char)'\r', encoded.GetChar(76));
    EXPECT_EQ((Char)'\n', encoded.GetChar(77));
}

TEST(Base64Test, WrapInputStream)
{
    AutoPtr<ArrayInputStream> source = new ArrayInputStream(Bytes("Zm9vYmFy"));
    AutoPtr<io::IInputStream> wrapped;
    ASSERT_TRUE(SUCCEEDED(Base64::GetDecoder()->Wrap(
            (io::IInputStream*)source.Get(), wrapped)));

    // One byte at a time first, then a block read, so both Read paths and the
    // buffered leftover bits are covered.
    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(wrapped->Read(value)));
    EXPECT_EQ((Integer)'f', value);

    Array<Byte> block(5);
    Integer number = 0;
    ASSERT_TRUE(SUCCEEDED(wrapped->Read(block, 0, 5, number)));
    ASSERT_EQ(5, number);
    const char* expected = "oobar";
    for (Integer i = 0;  i < number;  i++) {
        EXPECT_EQ((Byte)expected[i], block[i]);
    }

    // The stream is at eof now.
    ASSERT_TRUE(SUCCEEDED(wrapped->Read(value)));
    EXPECT_EQ(-1, value);
}

TEST(Base64Test, DecodeRejectsIllegalInput)
{
    AutoPtr<IBase64Decoder> decoder = Base64::GetDecoder();

    // The bulk decode reports an illegal character the way the Java
    // decode(byte[]) does, with IllegalArgumentException.
    Array<Byte> decoded;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            decoder->Decode(String("Zm9v!"), decoded));

    // A MIME decoder skips what a strict one rejects.
    Array<Byte> mime;
    EXPECT_TRUE(SUCCEEDED(Base64::GetMimeDecoder()->Decode(String("Zm9v!"), mime)));
    EXPECT_STREQ("foo", Ascii(mime).string());
}

TEST(Base64Test, WrapInputStreamRejectsIllegalInput)
{
    // The stream flavour reports it the way DecInputStream does in Java, with
    // an IOException, because that is what a reader can act on.
    AutoPtr<ArrayInputStream> source = new ArrayInputStream(Bytes("Zm9v!"));
    AutoPtr<io::IInputStream> wrapped;
    ASSERT_TRUE(SUCCEEDED(Base64::GetDecoder()->Wrap(
            (io::IInputStream*)source.Get(), wrapped)));

    Integer value = 0;
    ASSERT_TRUE(SUCCEEDED(wrapped->Read(value)));
    EXPECT_EQ((Integer)'f', value);
    ASSERT_TRUE(SUCCEEDED(wrapped->Read(value)));
    EXPECT_EQ((Integer)'o', value);
    ASSERT_TRUE(SUCCEEDED(wrapped->Read(value)));
    EXPECT_EQ((Integer)'o', value);

    EXPECT_EQ(como::io::E_IO_EXCEPTION, wrapped->Read(value));
}

TEST(Base64Test, EmptyInput)
{
    Array<Byte> nothing = Bytes("");

    // Nothing at all is written out as nothing at all, and read back in
    // as nothing at all.
    String encoded;
    ASSERT_TRUE(SUCCEEDED(Base64::GetEncoder()->EncodeToString(nothing, encoded)));
    EXPECT_STREQ("", encoded.string());

    Array<Byte> encodedBytes;
    ASSERT_TRUE(SUCCEEDED(Base64::GetEncoder()->Encode(nothing, encodedBytes)));
    EXPECT_EQ(0, (Integer)encodedBytes.GetLength());

    Array<Byte> decoded;
    ASSERT_TRUE(SUCCEEDED(Base64::GetDecoder()->Decode(String(""), decoded)));
    EXPECT_EQ(0, (Integer)decoded.GetLength());

    ASSERT_TRUE(SUCCEEDED(Base64::GetDecoder()->Decode(encodedBytes, decoded)));
    EXPECT_EQ(0, (Integer)decoded.GetLength());
}

TEST(Base64Test, EveryByteValueRoundTrip)
{
    Array<Byte> data(256);
    for (Integer i = 0;  i < 256;  i++) {
        data[i] = (Byte)i;
    }

    String encoded;
    ASSERT_TRUE(SUCCEEDED(Base64::GetEncoder()->EncodeToString(data, encoded)));

    // 256 bytes are 85 groups of four characters plus one group of four
    // characters for the byte that is left over, and that group is padded.
    EXPECT_EQ(344, (Integer)encoded.GetLength());
    EXPECT_STREQ("==", encoded.string() + 342);

    Array<Byte> decoded;
    ASSERT_TRUE(SUCCEEDED(Base64::GetDecoder()->Decode(encoded, decoded)));
    ASSERT_EQ(256, (Integer)decoded.GetLength());
    for (Integer i = 0;  i < 256;  i++) {
        EXPECT_EQ((Integer)(Byte)i, (Integer)decoded[i]) << i;
    }
}

TEST(Base64Test, DecodeRejectsBrokenPadding)
{
    AutoPtr<IBase64Decoder> decoder = Base64::GetDecoder();
    Array<Byte> decoded;

    // A single character is no group at all, a group whose padding is
    // followed by something else is none either, and neither is one that
    // begins with padding.
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, decoder->Decode(String("A"), decoded));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, decoder->Decode(String("Zg=x"), decoded));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, decoder->Decode(String("=AAA"), decoded));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, decoder->Decode(String("Zg==="), decoded));

    // The padding that belongs to a group is what the group is read with.
    ASSERT_TRUE(SUCCEEDED(decoder->Decode(String("Zg=="), decoded)));
    EXPECT_STREQ("f", Ascii(decoded).string());
}

TEST(Base64Test, TheAlphabetsDoNotMix)
{
    // '+' and '/' belong to the basic alphabet alone, '-' and '_' to the
    // one that is safe in a URL.
    Array<Byte> decoded;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
              Base64::GetUrlDecoder()->Decode(String("+/+/"), decoded));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
              Base64::GetDecoder()->Decode(String("-_-_"), decoded));

    // What the one writes out is not what the other one reads back in.
    Array<Byte> data(3);
    data[0] = (Byte)0xfb;
    data[1] = (Byte)0xff;
    data[2] = (Byte)0xbf;

    String basic, url;
    ASSERT_TRUE(SUCCEEDED(Base64::GetEncoder()->EncodeToString(data, basic)));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
              Base64::GetUrlDecoder()->Decode(basic, decoded));
    ASSERT_TRUE(SUCCEEDED(Base64::GetDecoder()->Decode(basic, decoded)));
    EXPECT_EQ(3, (Integer)decoded.GetLength());

    ASSERT_TRUE(SUCCEEDED(Base64::GetUrlEncoder()->EncodeToString(data, url)));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
              Base64::GetDecoder()->Decode(url, decoded));
    ASSERT_TRUE(SUCCEEDED(Base64::GetUrlDecoder()->Decode(url, decoded)));
    EXPECT_EQ(3, (Integer)decoded.GetLength());
}

TEST(Base64Test, MimeEncoderWithALineOfItsOwn)
{
    Array<Byte> newline(1);
    newline[0] = (Byte)'\n';

    AutoPtr<IBase64Encoder> encoder;
    ASSERT_TRUE(SUCCEEDED(Base64::GetMimeEncoder(8, newline, encoder)));

    String encoded;
    ASSERT_TRUE(SUCCEEDED(encoder->EncodeToString(Bytes("foobar"), encoded)));

    // Six bytes are eight characters, which is a whole line, and the line
    // that ends the output is not given a separator.
    EXPECT_STREQ("Zm9vYmFy", encoded.string());

    // A longer input is wrapped at every eight characters.
    ASSERT_TRUE(SUCCEEDED(encoder->EncodeToString(Bytes("foobarfoobar"), encoded)));
    EXPECT_STREQ("Zm9vYmFy\nZm9vYmFy", encoded.string());

    // A separator that holds a character of the alphabet is refused, and
    // so is a separator that is not there at all.
    Array<Byte> illegal(1);
    illegal[0] = (Byte)'A';
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
              Base64::GetMimeEncoder(8, illegal, encoder));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              Base64::GetMimeEncoder(8, Array<Byte>::Null(), encoder));

    // A length of nothing at all is an encoder that does not wrap.
    ASSERT_TRUE(SUCCEEDED(Base64::GetMimeEncoder(0, newline, encoder)));
    ASSERT_TRUE(SUCCEEDED(encoder->EncodeToString(Bytes("foobarfoobar"), encoded)));
    EXPECT_STREQ("Zm9vYmFyZm9vYmFy", encoded.string());
}

TEST(Base64Test, EncodeAndDecodeIntoAnArray)
{
    Array<Byte> data = Bytes("foobar");

    Array<Byte> encoded;
    ASSERT_TRUE(SUCCEEDED(Base64::GetEncoder()->Encode(data, encoded)));
    EXPECT_STREQ("Zm9vYmFy", Ascii(encoded).string());

    Array<Byte> decoded;
    ASSERT_TRUE(SUCCEEDED(Base64::GetDecoder()->Decode(encoded, decoded)));
    EXPECT_STREQ("foobar", Ascii(decoded).string());

    // The flavours that answer with how much was written or read.
    Array<Byte> target(6);
    Integer number = -1;
    ASSERT_TRUE(SUCCEEDED(Base64::GetDecoder()->Decode(encoded, target, number)));
    EXPECT_EQ(6, number);
    EXPECT_STREQ("foobar", Ascii(target).string());
}


//-------------------------------------------------------------------------
// What java answers when base64 encodes and decodes, every answer written as
// the bytes it produced: a line separator is then two bytes and not one.
//-------------------------------------------------------------------------

/** One row of the table below. */
struct WhatJavaAnsweredAboutBase64 {
    const char* row;
    const char* answers;
};

/** The bytes a field names, written as pairs of hexadecimal digits. */
static Array<Byte> BytesInHex(
    /* [in] */ const String& written)
{
    Array<Byte> bytes(written.GetLength() / 2);
    if (bytes.IsNull()) {
        return bytes;
    }

    for (Integer i = 0;  i < (Integer)bytes.GetLength();  i++) {
        String pair = written.Substring(2 * i, 2 * i + 2);
        bytes[i] = (Byte)strtol(pair.string(), nullptr, 16);
    }
    return bytes;
}

/** The bytes of an array, written as pairs of hexadecimal digits. */
static String HexOfTheBytes(
    /* [in] */ const Array<Byte>& bytes)
{
    String hex("");
    for (Integer i = 0;  i < (Integer)bytes.GetLength();  i++) {
        hex += String::Format("%02x", (Integer)(bytes[i] & 0xff));
    }
    return hex;
}

/** A text of those bytes, one byte to one character, as a reader would make. */
static String TextOfTheBytes(
    /* [in] */ const Array<Byte>& bytes)
{
    Integer length = (Integer)bytes.GetLength();
    Array<Char> chars(length);
    for (Integer i = 0;  i < length;  i++) {
        chars[i] = (Char)(bytes[i] & 0xff);
    }
    return String(chars, 0, length);
}

/** The scheme a row names. */
static ECode EncoderOfTheKind(
    /* [in] */ Char kind,
    /* [out] */ AutoPtr<IBase64Encoder>& encoder)
{
    if (kind == U'u') {
        encoder = Base64::GetUrlEncoder();
        return NOERROR;
    }
    if (kind == U'm' || kind == U'x') {
        encoder = Base64::GetMimeEncoder();
        return NOERROR;
    }
    if ((kind == U'w') || (kind == U'y') || (kind == U'z') || (kind == U't')) {
        Array<Byte> newline(1);
        newline[0] = (Byte)'\n';
        Integer lineMax = (kind == U'w') ? 8
                        : (kind == U'y') ? 1
                        : (kind == U'z') ? -1
                        : 7;
        return Base64::GetMimeEncoder(lineMax, newline, encoder);
    }
    if (kind == U'v') {
        Array<Byte> newline(1);
        newline[0] = (Byte)'A';
        return Base64::GetMimeEncoder(4, newline, encoder);
    }
    if (kind == U'n') {
        return Base64::GetEncoder()->WithoutPadding(encoder);
    }
    if (kind == U'q') {
        return Base64::GetUrlEncoder()->WithoutPadding(encoder);
    }
    encoder = Base64::GetEncoder();
    return NOERROR;
}

/** The scheme a row names. */
static AutoPtr<IBase64Decoder> DecoderOfTheKind(
    /* [in] */ Char kind)
{
    if (kind == U'u') {
        return Base64::GetUrlDecoder();
    }
    if (kind == U'm') {
        return Base64::GetMimeDecoder();
    }
    return Base64::GetDecoder();
}

/** One row of the table, answered the way the java probe answers it. */
static String AskAboutBase64(
    /* [in] */ const char* row)
{
    String all(row);
    Integer bar = all.IndexOf("|");
    if (bar < 0) {
        return String("!RuntimeException");
    }

    String what = all.Substring(0, bar);
    String written = all.Substring(bar + 1, all.GetLength());
    if (what.GetLength() < 3) {
        return String("!RuntimeException");
    }

    Char side = what.GetChar(0);
    Char kind = what.GetChar(2);
    Array<Byte> input = BytesInHex(written);

    if (side == (Char)'e') {
        AutoPtr<IBase64Encoder> encoder;
        ECode ec = EncoderOfTheKind(kind, encoder);
        if (FAILED(ec) || nullptr == encoder.Get()) {
            return String("!IllegalArgumentException");
        }

        String encoded;
        ec = encoder->EncodeToString(input, encoded);
        if (FAILED(ec)) {
            return String("!IllegalArgumentException");
        }

        Array<Byte> bytes(encoded.GetByteLength());
        for (Integer i = 0;  i < (Integer)bytes.GetLength();  i++) {
            bytes[i] = (Byte)encoded.string()[i];
        }
        return HexOfTheBytes(bytes);
    }

    AutoPtr<IBase64Decoder> decoder = DecoderOfTheKind(kind);
    if (nullptr == decoder.Get()) {
        return String("!RuntimeException");
    }

    Array<Byte> decoded;
    ECode ec = decoder->Decode(TextOfTheBytes(input), decoded);
    if (FAILED(ec)) {
        return String("!IllegalArgumentException");
    }
    return HexOfTheBytes(decoded);
}

static const WhatJavaAnsweredAboutBase64 JAVA_ANSWERED_ABOUT_BASE64[] = {
    { "e:b|", "" },
    { "e:b|66", "5a673d3d" },
    { "e:b|666f", "5a6d383d" },
    { "e:b|666f6f", "5a6d3976" },
    { "e:b|666f6f62", "5a6d397659673d3d" },
    { "e:b|666f6f6261", "5a6d3976596d453d" },
    { "e:b|666f6f626172", "5a6d3976596d4679" },
    { "e:b|ffff", "2f2f383d" },
    { "e:b|fbffbe0", "2b2f2b2b" },
    { "e:b|000000", "41414141" },
    { "e:u|fbfffbe0", "2d5f5f3734413d3d" },
    { "e:u|666f6f", "5a6d3976" },
    { "e:n|", "" },
    { "e:n|66", "5a67" },
    { "e:n|666f", "5a6d38" },
    { "e:n|666f6f", "5a6d3976" },
    { "e:q|fbfffbe0", "2d5f5f373441" },
    { "e:q|66", "5a67" },
    { "e:m|666f6f", "5a6d3976" },
    { "e:m|000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f202122232425262728292a2b2c2d2e2f303132333435363738393a3b3c3d3e3f40414243444546474849", "41414543417751464267634943516f4c4441304f4478415245684d554652595847426b6147787764486838674953496a4a43556d4a7967704b6973734c5334764d4445794d7a51314e6a63340d0a4f546f375044302b50304242516b4e4552555a4853456b3d" },
    { "e:w|000102030405060708090a0b0c0d", "41414543417751460a4267634943516f4c0a4441303d" },
    { "e:w|000102030405060708", "41414543417751460a42676349" },
    { "e:x|000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f202122232425262728292a2b2c2d2e2f303132333435363738393a3b3c3d3e3f40414243444546474849", "41414543417751464267634943516f4c4441304f4478415245684d554652595847426b6147787764486838674953496a4a43556d4a7967704b6973734c5334764d4445794d7a51314e6a63340d0a4f546f375044302b50304242516b4e4552555a4853456b3d" },
    { "e:m|000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f202122232425262728292a2b2c2d2e2f3031323334353637", "41414543417751464267634943516f4c4441304f4478415245684d554652595847426b6147787764486838674953496a4a43556d4a7967704b6973734c5334764d4445794d7a51314e6a633d" },
    { "e:m|000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f202122232425262728292a2b2c2d2e2f303132333435363738", "41414543417751464267634943516f4c4441304f4478415245684d554652595847426b6147787764486838674953496a4a43556d4a7967704b6973734c5334764d4445794d7a51314e6a6334" },
    { "e:m|000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f202122232425262728292a2b2c2d2e2f30313233343536373839", "41414543417751464267634943516f4c4441304f4478415245684d554652595847426b6147787764486838674953496a4a43556d4a7967704b6973734c5334764d4445794d7a51314e6a63340d0a4f513d3d" },
    { "e:m|000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f202122232425262728292a2b2c2d2e2f303132333435363738393a3b3c3d3e3f404142434445464748494a4b4c4d4e4f505152535455565758595a5b5c5d5e5f606162636465666768696a6b6c6d6e6f7071", "41414543417751464267634943516f4c4441304f4478415245684d554652595847426b6147787764486838674953496a4a43556d4a7967704b6973734c5334764d4445794d7a51314e6a63340d0a4f546f375044302b50304242516b4e4552555a4853456c4b5330784e546b395155564a54564656575631685a576c746358563566594746695932526c5a6d646f615770726247317562334278" },
    { "e:w|000102030405", "4141454341775146" },
    { "e:w|0001020304050607", "41414543417751460a4267633d" },
    { "d:b|5a6d3976", "666f6f" },
    { "d:b|5a6d383d", "666f" },
    { "d:b|5a673d3d", "66" },
    { "d:b|5a67", "66" },
    { "d:b|5a673d", "!IllegalArgumentException" },
    { "d:b|", "" },
    { "d:b|3d", "!IllegalArgumentException" },
    { "d:b|5a673d3d3d", "!IllegalArgumentException" },
    { "d:b|5a673d3d3d3d", "!IllegalArgumentException" },
    { "d:b|5a6d39765967", "666f6f62" },
    { "d:b|5a6d397659", "!IllegalArgumentException" },
    { "d:b|5a6d39765a6d3976", "666f6f666f6f" },
    { "d:b|5a6d39760a", "!IllegalArgumentException" },
    { "d:b|5a6d397621", "!IllegalArgumentException" },
    { "d:b|5a6d39762d", "!IllegalArgumentException" },
    { "d:b|5a6d39765f", "!IllegalArgumentException" },
    { "d:b|5a68", "66" },
    { "d:b|5a6d", "66" },
    { "d:u|5a6d3976", "666f6f" },
    { "d:u|2d5f", "fb" },
    { "d:u|5a673d3d", "66" },
    { "d:u|5a6d39762b", "!IllegalArgumentException" },
    { "d:u|5a6d39762f", "!IllegalArgumentException" },
    { "d:m|5a6d39760a", "666f6f" },
    { "d:m|5a6d39760d0a", "666f6f" },
    { "d:m|5a6d397621", "666f6f" },
    { "d:m|5a6d39762d", "666f6f" },
    { "d:m|5a6d39760a5a6d3976", "666f6f666f6f" },
    { "d:m|5a6d397620", "666f6f" },
    { "d:m|5a673d3d", "66" },
    { "e:y|666f6f", "5a6d3976" },
    { "e:y|666f6f62", "5a6d397659673d3d" },
    { "e:z|666f6f", "5a6d3976" },
    { "e:v|666f6f", "!IllegalArgumentException" },
    { "e:b|666f6f0a", "5a6d397643673d3d" },
    { "e:t|666f6f62", "5a6d39760a59673d3d" },
    { "e:t|000102030405060708090a0b0c0d", "414145430a417751460a426763490a43516f4c0a4441303d" },
    { "d:b|5a673d3d5a673d3d", "!IllegalArgumentException" },
    { "d:b|5a6d39763d", "!IllegalArgumentException" },
    { "d:b|3d3d", "!IllegalArgumentException" },
    { "d:m|5a673d3d21", "66" },
    { "d:b|5a673d3d21", "!IllegalArgumentException" },
    { "d:m|5a673d3d0a", "66" },
    { "d:m|5a673d3d5a673d3d", "!IllegalArgumentException" },
};

#define HOW_MANY_JAVA_ANSWERED_ABOUT_BASE64 \
    ((Integer)(sizeof(JAVA_ANSWERED_ABOUT_BASE64) / \
               sizeof(JAVA_ANSWERED_ABOUT_BASE64[0])))

TEST(Base64Test, WhatJavaAnswersToEachOfTheseRunsOverBase64)
{
    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERED_ABOUT_BASE64;  i++) {
        String got = AskAboutBase64(JAVA_ANSWERED_ABOUT_BASE64[i].row);
        EXPECT_STREQ(JAVA_ANSWERED_ABOUT_BASE64[i].answers, got.string())
                << "the row: " << JAVA_ANSWERED_ABOUT_BASE64[i].row;
    }
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}




//---- What java answers to each of these runs ----

/** The bytes as pairs of lowercase hexadecimal digits. */
static String HexOf(
    /* [in] */ const Array<Byte>& bytes)
{
    if (bytes.IsNull()) {
        return String("");
    }
    String out("");
    for (Long i = 0;  i < bytes.GetLength();  i++) {
        out += String::Format("%02x", bytes[i] & 0xff);
    }
    return out;
}

/** The bytes a hex token stands for, "41*100" being one byte repeated. */
static Array<Byte> BytesOfHex(
    /* [in] */ const String& hex)
{
    if (hex.GetLength() == 0) {
        return Array<Byte>(0);
    }

    Integer star = hex.IndexOf("*");
    if (star >= 0) {
        Integer one = (Integer)strtol(hex.Substring(0, star).string(), nullptr, 16);
        Integer many = atoi(hex.Substring(star + 1).string());
        Array<Byte> all(many);
        for (Integer i = 0;  i < many;  i++) {
            all[i] = (Byte)one;
        }
        return all;
    }

    Integer length = hex.GetLength() / 2;
    Array<Byte> all(length);
    for (Integer i = 0;  i < length;  i++) {
        all[i] = (Byte)strtol(hex.Substring(i * 2, i * 2 + 2).string(), nullptr, 16);
    }
    return all;
}

/** The text a written one stands for: \r \n and %20 spell themselves. */
static String TextOfWritten(
    /* [in] */ const String& written)
{
    String text("");
    Integer at = 0;
    while (at < written.GetLength()) {
        if (written.IndexOf("\\r", at) == at) {
            text += String("\r");
            at += 2;
        }
        else if (written.IndexOf("\\n", at) == at) {
            text += String("\n");
            at += 2;
        }
        else if (written.IndexOf("%20", at) == at) {
            text += String(" ");
            at += 3;
        }
        else {
            text += written.Substring(at, at + 1);
            at++;
        }
    }
    return text;
}

/** The bytes a written text stands for. */
static Array<Byte> BytesOfText(
    /* [in] */ const String& written)
{
    String text = TextOfWritten(written);
    Array<Byte> bytes(text.GetLength());
    for (Integer i = 0;  i < bytes.GetLength();  i++) {
        bytes[i] = (Byte)text.GetChar(i);
    }
    return bytes;
}

/** The name java gives to what a call was refused with. */
static String NameOfWhatWentWrong(
    /* [in] */ ECode ec)
{
    if (ec == como::E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("IllegalArgumentException");
    }
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("NullPointerException");
    }
    return String::Format("%d", ec);
}

static String RefusedBy(
    /* [in] */ ECode ec)
{
    return String("!") + NameOfWhatWentWrong(ec);
}

/** An encoder with four to a line and the given separator, CRLF by default. */
static ECode EncoderWithLineOf(
    /* [in] */ Integer lineLength,
    /* [in] */ const String& separator,
    /* [out] */ AutoPtr<IBase64Encoder>& encoder)
{
    Integer length = separator.GetLength();
    Array<Byte> bytes(length > 0 ? length : 0);
    for (Integer i = 0;  i < length;  i++) {
        bytes[i] = (Byte)separator.GetChar(i);
    }
    return Base64::GetMimeEncoder(lineLength, bytes, encoder);
}

/**
 * One run of the table: what java answered to one step of it, answered the
 * same way here.
 */
static String AskOfBase64(
    /* [in] */ const char* row)
{
    String spec(row);
    Integer colon = spec.IndexOf(":");
    String op = spec.Substring(0, colon);
    String rest = spec.Substring(colon + 1);

    // Encoding
    if (op.Equals("e") || op.Equals("eu") || op.Equals("en") || op.Equals("es") ||
        op.StartsWith("em")) {
        AutoPtr<IBase64Encoder> encoder;
        ECode ec = NOERROR;
        if (op.Equals("eu")) {
            encoder = Base64::GetUrlEncoder();
        }
        else if (op.Equals("em")) {
            encoder = Base64::GetMimeEncoder();
        }
        else if (op.Equals("emb")) {
            ec = EncoderWithLineOf(4, String("X"), encoder);
        }
        else if (op.StartsWith("em")) {
            ec = EncoderWithLineOf(atoi(op.Substring(2).string()), String("\r\n"), encoder);
        }
        else if (op.Equals("en")) {
            AutoPtr<IBase64Encoder> basic = Base64::GetEncoder();
            ec = basic->WithoutPadding(encoder);
        }
        else {
            encoder = Base64::GetEncoder();
        }
        if (FAILED(ec) || (nullptr == encoder.Get())) {
            return (FAILED(ec)) ? RefusedBy(ec) : String("!NullPointerException");
        }

        Array<Byte> src = BytesOfHex(rest);
        if (op.Equals("es")) {
            String text;
            ec = encoder->EncodeToString(src, text);
            if (FAILED(ec)) {
                return RefusedBy(ec);
            }
            return HexOf(BytesOfText(text));
        }

        Array<Byte> dst;
        ec = encoder->Encode(src, dst);
        if (FAILED(ec)) {
            return RefusedBy(ec);
        }
        return HexOf(dst);
    }

    // Encoding into an array of a given size
    if (op.Equals("et")) {
        Integer comma = rest.IndexOf(",");
        Array<Byte> src = BytesOfHex(rest.Substring(0, comma));
        Array<Byte> dst(atoi(rest.Substring(comma + 1).string()));
        Integer number = -1;
        ECode ec = Base64::GetEncoder()->Encode(src, dst, number);
        if (FAILED(ec)) {
            return RefusedBy(ec);
        }
        return String::Format("%d", number);
    }

    // Decoding
    if (op.Equals("d") || op.Equals("ds") || op.Equals("du") || op.Equals("dm") ||
        op.Equals("dt")) {
        AutoPtr<IBase64Decoder> decoder;
        if (op.Equals("du")) {
            decoder = Base64::GetUrlDecoder();
        }
        else if (op.Equals("dm")) {
            decoder = Base64::GetMimeDecoder();
        }
        else {
            decoder = Base64::GetDecoder();
        }
        if (nullptr == decoder.Get()) {
            return String("!NullPointerException");
        }

        if (op.Equals("dt")) {
            Integer comma = rest.LastIndexOf(",");
            Array<Byte> src = BytesOfText(rest.Substring(0, comma));
            Array<Byte> dst(atoi(rest.Substring(comma + 1).string()));
            Integer number = -1;
            ECode ec = decoder->Decode(src, dst, number);
            if (FAILED(ec)) {
                return RefusedBy(ec);
            }
            return String::Format("%d", number);
        }

        Array<Byte> dst;
        ECode ec;
        if (op.Equals("ds")) {
            ec = decoder->Decode(TextOfWritten(rest), dst);
        }
        else {
            ec = decoder->Decode(BytesOfText(rest), dst);
        }
        if (FAILED(ec)) {
            return RefusedBy(ec);
        }
        return HexOf(dst);
    }

    return String("!RuntimeException");
}

struct WhatJavaAnsweredOfBase64 {
    const char* spec;
    const char* answer;
};

static const WhatJavaAnsweredOfBase64 JAVA_ANSWERED_OF_BASE64[] = {
    { "e:", "" },
    { "e:00", "41413d3d" },
    { "e:0001", "4141453d" },
    { "e:000102", "41414543" },
    { "e:00010203", "4141454341773d3d" },
    { "e:ff", "2f773d3d" },
    { "e:ffff", "2f2f383d" },
    { "e:ffffff", "2f2f2f2f" },
    { "e:fbff", "2b2f383d" },
    { "e:ffbf", "2f37383d" },
    { "e:41*76", "5155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251513d3d" },
    { "e:41*77", "515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155453d" },
    { "e:41*100", "51554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251513d3d" },
    { "eu:", "" },
    { "eu:00", "41413d3d" },
    { "eu:fbff", "2d5f383d" },
    { "eu:ffbf", "5f37383d" },
    { "eu:41*100", "51554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251513d3d" },
    { "en:", "" },
    { "en:00", "4141" },
    { "en:0001", "414145" },
    { "en:000102", "41414543" },
    { "en:00010203", "414145434177" },
    { "en:41*100", "5155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425151" },
    { "em:", "" },
    { "em:00", "41413d3d" },
    { "em:41*75", "515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546420d0a515546425155464251554642515546425155464251554642" },
    { "em:41*76", "515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546420d0a51554642515546425155464251554642515546425155464251513d3d" },
    { "em:41*77", "515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546420d0a5155464251554642515546425155464251554642515546425155453d" },
    { "em:41*100", "515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546420d0a515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251513d3d" },
    { "em4:00", "41413d3d" },
    { "em4:41*10", "515546420d0a515546420d0a515546420d0a51513d3d" },
    { "em4:41*100", "515546420d0a515546420d0a515546420d0a515546420d0a515546420d0a515546420d0a515546420d0a515546420d0a515546420d0a515546420d0a515546420d0a515546420d0a515546420d0a515546420d0a515546420d0a515546420d0a515546420d0a515546420d0a515546420d0a515546420d0a515546420d0a515546420d0a515546420d0a515546420d0a515546420d0a515546420d0a515546420d0a515546420d0a515546420d0a515546420d0a515546420d0a515546420d0a515546420d0a51513d3d" },
    { "emb:00", "!IllegalArgumentException" },
    { "es:", "" },
    { "es:00", "41413d3d" },
    { "es:41*100", "51554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251513d3d" },
    { "et:00,4", "4" },
    { "et:00,5", "4" },
    { "et:00,3", "!IllegalArgumentException" },
    { "et:000102,4", "4" },
    { "et:000102,2", "!IllegalArgumentException" },
    { "et:,0", "0" },
    { "et:,1", "0" },
    { "d:", "" },
    { "d:AA==", "00" },
    { "d:AAA=", "0000" },
    { "d:AAAA", "000000" },
    { "d:AA", "00" },
    { "d:AAA", "0000" },
    { "d:A", "!IllegalArgumentException" },
    { "d:AB", "00" },
    { "d:ABC", "0010" },
    { "d:AB==", "00" },
    { "d:AAAAA", "!IllegalArgumentException" },
    { "d:AAAAAA==", "00000000" },
    { "d:AA==AA==", "!IllegalArgumentException" },
    { "d:AA=A", "!IllegalArgumentException" },
    { "d:A===", "!IllegalArgumentException" },
    { "d:====", "!IllegalArgumentException" },
    { "d:=", "!IllegalArgumentException" },
    { "d:AA===", "!IllegalArgumentException" },
    { "d:AAAA====", "!IllegalArgumentException" },
    { "d:AA==%20", "!IllegalArgumentException" },
    { "d:%20AA==", "!IllegalArgumentException" },
    { "d:AA==\n", "!IllegalArgumentException" },
    { "d:AA==\r\n", "!IllegalArgumentException" },
    { "d:-_8=", "!IllegalArgumentException" },
    { "d:+/8=", "fbff" },
    { "ds:AA==", "00" },
    { "ds:AAAA", "000000" },
    { "ds:AA", "00" },
    { "ds:", "" },
    { "du:-_8=", "fbff" },
    { "du:+/8=", "!IllegalArgumentException" },
    { "du:AA==", "00" },
    { "du:AAAA", "000000" },
    { "du:AA", "00" },
    { "du:-_8", "fbff" },
    { "dm:AA==", "00" },
    { "dm:AA==AA==", "!IllegalArgumentException" },
    { "dm:AA==*AA==", "!IllegalArgumentException" },
    { "dm:AA==-AA==", "!IllegalArgumentException" },
    { "dm:AA==\r\nAA==", "!IllegalArgumentException" },
    { "dm:AA== \n AA==", "!IllegalArgumentException" },
    { "dm:AA", "00" },
    { "dm:AA=A", "!IllegalArgumentException" },
    { "dm:A", "!IllegalArgumentException" },
    { "dm:", "" },
    { "dt:AAAA,3", "3" },
    { "dt:AAAA,4", "3" },
    { "dt:AAAA,2", "!IllegalArgumentException" },
    { "dt:AA==,1", "1" },
    { "dt:AA==,0", "!IllegalArgumentException" },
    { "dt:,0", "0" },
    { "dt:AAAAA,4", "!IllegalArgumentException" },
    { "d:AAAAAA", "00000000" },
    { "d:AAAAAAAA", "000000000000" },
    { "d:AA==AA", "!IllegalArgumentException" },
    { "dm:AA==%20", "00" },
    { "dm:%20", "" },
    { "dm:%20%20", "" },
    { "dm:=", "!IllegalArgumentException" },
    { "dm:AA==A", "!IllegalArgumentException" },
    { "dm:AAAA==", "!IllegalArgumentException" },
    { "dm:AAAA=", "!IllegalArgumentException" },
    { "dm:A=A=", "!IllegalArgumentException" },
    { "dm:A A = A", "!IllegalArgumentException" },
    { "dm:AAAAAA", "00000000" },
    { "dm:AAAAA", "!IllegalArgumentException" },
    { "dt:AAAA,10", "3" },
    { "dt:AA==,10", "1" },
    { "dt:AA,10", "1" },
    { "em0:41*10", "51554642515546425155464251513d3d" },
    { "em2:41*10", "51554642515546425155464251513d3d" },
    { "em6:41*10", "515546420d0a515546420d0a515546420d0a51513d3d" },
    { "et:41*100,140", "136" },
    { "et:41*100,139", "136" },
    { "d:AA==%20%20", "!IllegalArgumentException" },
    { "du:AA==AA==", "!IllegalArgumentException" },
    { "dm:!!!!", "" },
    { "dm:AA!!==", "00" },
    { "em:41*57", "51554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642" },
    { "em:41*114", "515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546420d0a51554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642" },
    { "em4:41*3", "51554642" },
    { "em4:41*6", "515546420d0a51554642" },
    { "em:41*56", "5155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155464251554642515546425155453d" },
};

#define HOW_MANY_JAVA_ANSWERS_OF_BASE64 \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_BASE64) / sizeof(JAVA_ANSWERED_OF_BASE64[0])))

TEST(Base64Test, WhatJavaAnswersToEachOfTheseRuns)
{
    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERS_OF_BASE64;  i++) {
        String got = AskOfBase64(JAVA_ANSWERED_OF_BASE64[i].spec);
        EXPECT_STREQ(JAVA_ANSWERED_OF_BASE64[i].answer, got.string())
                << "the run: " << JAVA_ANSWERED_OF_BASE64[i].spec;
    }
}
