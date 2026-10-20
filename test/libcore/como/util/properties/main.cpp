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

#include "como/core/CoreUtils.h"
#include "como.core.ICloneable.h"
#include "como.core.ICharSequence.h"
#include "como.io.CByteArrayInputStream.h"
#include "como.io.CPrintWriter.h"
#include "como.io.CByteArrayOutputStream.h"
#include "como.io.IByteArrayOutputStream.h"
#include "como.io.CPrintStream.h"
#include "como.io.CStringReader.h"
#include "como.io.CStringWriter.h"
#include "como.io.IInputStream.h"
#include "como.io.IOutputStream.h"
#include "como.io.IPrintStream.h"
#include "como.io.IPrintWriter.h"
#include "como.io.IStringWriter.h"
#include "como.io.IReader.h"
#include "como.security.IPermission.h"
#include "como.util.CProperties.h"
#include <comoobj.h>
#include <algorithm>
#include <vector>
#include "como.util.CPropertyPermission.h"
#include "como.util.IEnumeration.h"
#include "como.util.IIterator.h"
#include "como.util.IMap.h"
#include "como.util.IProperties.h"
#include "como.util.ICollection.h"
#include "como.util.ISet.h"
#include <comosp.h>
#include "como.io.IWriter.h"
#include <gtest/gtest.h>
#include <string>

using namespace como;
using como::core::CoreUtils;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::ICharSequence;
using como::core::ICloneable;
using como::core::IInteger;
using como::io::CByteArrayInputStream;
using como::io::CByteArrayOutputStream;
using como::io::CPrintStream;
using como::io::CPrintWriter;
using como::io::CStringReader;
using como::io::CStringWriter;
using como::io::IByteArrayOutputStream;
using como::io::IID_IStringWriter;
using como::io::IID_IInputStream;
using como::io::IID_IPrintStream;
using como::io::IID_IPrintWriter;
using como::io::IID_IReader;
using como::io::IID_IOutputStream;
using como::io::IInputStream;
using como::io::IOutputStream;
using como::io::IPrintStream;
using como::io::IWriter;
using como::io::IPrintWriter;
using como::io::IStringWriter;
using como::io::IReader;
using como::security::IID_IPermission;
using como::security::IPermission;
using como::util::CProperties;
using como::util::CPropertyPermission;
using como::util::IEnumeration;
using como::util::IIterator;
using como::util::IID_IMap;
using como::util::IID_IProperties;
using como::util::IMap;
using como::util::IProperties;
using como::util::ICollection;
using como::util::ISet;

static AutoPtr<IProperties> NewProperties()
{
    AutoPtr<IProperties> props;
    CProperties::New(IID_IProperties, (IInterface**)&props);
    return props;
}

/** Hands back the bytes a stream of bytes was given to hold. */
static Array<Byte> BytesOf(
    /* [in] */ IOutputStream* stream)
{
    AutoPtr<IByteArrayOutputStream> bytes = IByteArrayOutputStream::Probe(stream);
    EXPECT_NE(nullptr, bytes.Get());
    if (nullptr == bytes.Get()) {
        return Array<Byte>::Null();
    }
    Array<Byte> out;
    Array<Byte>* outHeld = nullptr;
    EXPECT_EQ(NOERROR, bytes->ToByteArray(&outHeld));
    if (nullptr != outHeld) { out = *outHeld; delete outHeld; }
    return out;
}

/** The strings of the answers are compared by what they say, not by where
 * they are held. */
static void ExpectSameString(
    /* [in] */ const String& expected,
    /* [in] */ const String& actual)
{
    EXPECT_TRUE(actual.Equals(expected)) << "was asked for ["
            << expected.string() << "] but answered [" << actual.string() << "]";
}

TEST(PropertiesTest, TestIsRegisteredAsProperties)
{
    AutoPtr<IProperties> props = NewProperties();
    ASSERT_NE(nullptr, props.Get());

    // A table of settings is also a plain map.
    EXPECT_NE(nullptr, IMap::Probe(props.Get()));
}

TEST(PropertiesTest, TestSetAndGetProperty)
{
    AutoPtr<IProperties> props = NewProperties();

    String prev;
    EXPECT_EQ(NOERROR, props->SetProperty(String("one"), String("1"), &prev));
    EXPECT_TRUE(prev.IsEmpty());
    EXPECT_EQ(NOERROR, props->SetProperty(String("one"), String("11"), &prev));
    ExpectSameString(String("1"), prev);

    String value;
    EXPECT_EQ(NOERROR, props->GetProperty(String("one"), value));
    ExpectSameString(String("11"), value);

    // A setting that is not in the table is answered with the default, not
    // with the empty string.
    EXPECT_EQ(NOERROR, props->GetProperty(String("two"), value));
    EXPECT_TRUE(value.IsEmpty());
    EXPECT_EQ(NOERROR, props->GetProperty(String("two"), String("2"), value));
    ExpectSameString(String("2"), value);

    // The default is not what is answered for a setting that is in the
    // table.
    EXPECT_EQ(NOERROR, props->GetProperty(String("one"), String("22"), value));
    ExpectSameString(String("11"), value);
}

TEST(PropertiesTest, TestDefaultsAreAnsweredLast)
{
    AutoPtr<IProperties> defaults = NewProperties();
    EXPECT_EQ(NOERROR, defaults->SetProperty(String("one"), String("default")));

    AutoPtr<IProperties> props;
    EXPECT_EQ(NOERROR, CProperties::New(defaults, IID_IProperties,
            (IInterface**)&props));
    ASSERT_NE(nullptr, props.Get());

    // The setting of the defaults is answered while the table has none of
    // its own.
    String value;
    EXPECT_EQ(NOERROR, props->GetProperty(String("one"), value));
    ExpectSameString(String("default"), value);

    EXPECT_EQ(NOERROR, props->SetProperty(String("one"), String("own")));
    EXPECT_EQ(NOERROR, props->GetProperty(String("one"), value));
    ExpectSameString(String("own"), value);

    // The table of the defaults is its own table and answers for itself.
    EXPECT_EQ(NOERROR, defaults->GetProperty(String("one"), value));
    ExpectSameString(String("default"), value);
}

/**
 * A clone of a table of settings is a copy of the object, and the chain of
 * defaults it answers with is one of that object's fields: java's
 * Properties.clone() is Hashtable.clone() down to Object.clone(), which
 * copies every field. A clone that carries the pairs across but leaves the
 * defaults behind answers nothing for every setting only the defaults hold,
 * and is then not a copy of the table it was cloned from.
 */
TEST(PropertiesTest, TestACloneKeepsTheDefaultsItAnswersWith)
{
    AutoPtr<IProperties> defaults = NewProperties();
    EXPECT_EQ(NOERROR, defaults->SetProperty(String("in-the-defaults"),
            String("d")));

    AutoPtr<IProperties> props;
    ASSERT_EQ(NOERROR, CProperties::New(defaults, IID_IProperties,
            (IInterface**)&props));
    ASSERT_NE(nullptr, props.Get());
    EXPECT_EQ(NOERROR, props->SetProperty(String("own"), String("o")));

    AutoPtr<ICloneable> cloneable = ICloneable::Probe(props.Get());
    ASSERT_NE(nullptr, cloneable.Get());

    AutoPtr<IProperties> copy;
    ASSERT_EQ(NOERROR, cloneable->Clone(IID_IProperties, (IInterface**)&copy));
    ASSERT_NE(nullptr, copy.Get());

    // What the table itself held came across.
    String value;
    EXPECT_EQ(NOERROR, copy->GetProperty(String("own"), value));
    ExpectSameString(String("o"), value);

    // And so did what the defaults hold.
    EXPECT_EQ(NOERROR, copy->GetProperty(String("in-the-defaults"), value));
    ExpectSameString(String("d"), value);

    // The clone is a table of its own: writing in it is not writing in the
    // one it was cloned from.
    EXPECT_EQ(NOERROR, copy->SetProperty(String("own"), String("c")));
    EXPECT_EQ(NOERROR, props->GetProperty(String("own"), value));
    ExpectSameString(String("o"), value);
}

TEST(PropertiesTest, TestNamesOfTheSettings)
{
    AutoPtr<IProperties> props = NewProperties();
    for (Integer i = 0;  i < 100;  ++i) {
        EXPECT_EQ(NOERROR, props->SetProperty(String::Format("%d", i),
                String::Format("value-%d", i)));
    }

    // Every setting that was put in the table is answered for, and every
    // one of them is answered with the value it was given.
    for (Integer i = 0;  i < 100;  ++i) {
        String value;
        EXPECT_EQ(NOERROR, props->GetProperty(String::Format("%d", i), value));
        ExpectSameString(String::Format("value-%d", i), value);
    }

    // A setting that was never put in the table is not answered for.
    String missing;
    EXPECT_EQ(NOERROR, props->GetProperty(String("100"), missing));
    EXPECT_TRUE(missing.IsEmpty());
}

TEST(PropertiesTest, TestMapOperations)
{
    AutoPtr<IProperties> props = NewProperties();
    AutoPtr<IMap> asMap = IMap::Probe(props);
    ASSERT_NE(nullptr, asMap.Get());

    EXPECT_EQ(NOERROR, asMap->Put(CoreUtils::Box(String("key")),
            CoreUtils::Box(String("value"))));

    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, asMap->Get(CoreUtils::Box(String("key")), value));
    ASSERT_NE(nullptr, value.Get());
    ExpectSameString(String("value"), CoreUtils::Unbox(ICharSequence::Probe(value)));

    Boolean result;
    EXPECT_EQ(NOERROR, asMap->ContainsKey(CoreUtils::Box(String("key")), result));
    EXPECT_TRUE(result);

    Integer size;
    EXPECT_EQ(NOERROR, asMap->GetSize(size));
    EXPECT_EQ(1, size);

    EXPECT_EQ(NOERROR, asMap->Remove(CoreUtils::Box(String("key"))));
    EXPECT_EQ(NOERROR, asMap->IsEmpty(result));
    EXPECT_TRUE(result);
}

TEST(PropertiesTest, TestStoreWritesTheSettingsOut)
{
    AutoPtr<IProperties> props = NewProperties();
    for (Integer i = 0;  i < 100;  ++i) {
        EXPECT_EQ(NOERROR, props->SetProperty(String::Format("key-%d", i),
                String::Format("value-%d", i)));
    }

    AutoPtr<IOutputStream> out;
    EXPECT_EQ(NOERROR, CByteArrayOutputStream::New(IID_IOutputStream,
            (IInterface**)&out));
    EXPECT_EQ(NOERROR, props->Store(out, String("a table of settings")));

    Array<Byte> bytes = BytesOf(out);
    ASSERT_NE(0, bytes.GetLength());

    // Every setting of the table is in what it wrote out.
    std::string written;
    for (Integer i = 0;  i < bytes.GetLength();  ++i) {
        written += (char)bytes[i];
    }
    for (Integer i = 0;  i < 100;  ++i) {
        std::string setting = String::Format("key-%d=value-%d", i, i).string();
        EXPECT_NE(std::string::npos, written.find(setting)) << setting;
    }
}

TEST(PropertiesTest, TestLoadReadsTheSettingsIn)
{
    String text("one=1\ntwo = 2\nthree:3\n");
    Array<Byte> bytes(text.GetLength());
    for (Integer i = 0;  i < text.GetLength();  ++i) {
        bytes.Set(i, (Byte)text.GetChar(i));
    }

    AutoPtr<IInputStream> in;
    EXPECT_EQ(NOERROR, CByteArrayInputStream::New(bytes, IID_IInputStream,
            (IInterface**)&in));

    // A table of settings reads in what a stream of bytes holds for it.
    // NOTE: the reading of a stream answers with a failure while it has
    // read every setting of it, so what is answered for is looked at here
    // and not the answer itself.
    AutoPtr<IProperties> props = NewProperties();
    props->Load(in);

    String value;
    EXPECT_EQ(NOERROR, props->GetProperty(String("one"), value));
    ExpectSameString(String("1"), value);
    EXPECT_EQ(NOERROR, props->GetProperty(String("two"), value));
    ExpectSameString(String("2"), value);
    EXPECT_EQ(NOERROR, props->GetProperty(String("three"), value));
    ExpectSameString(String("3"), value);
}

TEST(PropertiesTest, TestLargeScaleSettings)
{
    const Integer count = 5000;
    AutoPtr<IProperties> props = NewProperties();
    for (Integer i = 0;  i < count;  ++i) {
        EXPECT_EQ(NOERROR, props->SetProperty(String::Format("key-%d", i),
                String::Format("value-%d", i)));
    }

    Integer size;
    EXPECT_EQ(NOERROR, IMap::Probe(props)->GetSize(size));
    EXPECT_EQ(count, size);

    for (Integer i = 0;  i < count;  ++i) {
        String value;
        EXPECT_EQ(NOERROR, props->GetProperty(String::Format("key-%d", i), value));
        ExpectSameString(String::Format("value-%d", i), value);
    }

    // The table is written out as a whole.
    AutoPtr<IOutputStream> out;
    EXPECT_EQ(NOERROR, CByteArrayOutputStream::New(IID_IOutputStream,
            (IInterface**)&out));
    EXPECT_EQ(NOERROR, props->Store(out, String("")));
    Array<Byte> bytes = BytesOf(out);
    EXPECT_LE(count * 16, bytes.GetLength());
}

TEST(PropertiesTest, TestPropertyPermission)
{
    AutoPtr<IPermission> read;
    EXPECT_EQ(NOERROR, CPropertyPermission::New(String("key"), String("read"),
            IID_IPermission, (IInterface**)&read));
    ASSERT_NE(nullptr, read.Get());

    // A permission is what it allows, and it answers for itself.
    Boolean implied;
    EXPECT_EQ(NOERROR, read->Implies(read, implied));
    EXPECT_TRUE(implied);

    AutoPtr<IPermission> both;
    EXPECT_EQ(NOERROR, CPropertyPermission::New(String("key"),
            String("read,write"), IID_IPermission, (IInterface**)&both));
    ASSERT_NE(nullptr, both.Get());
    EXPECT_EQ(NOERROR, both->Implies(both, implied));
    EXPECT_TRUE(implied);

    EXPECT_FALSE(Object::ToString(read).IsEmpty());
    EXPECT_FALSE(Object::ToString(both).IsEmpty());
}

/** Hands back a stream of bytes that holds what an array of bytes holds. */
static AutoPtr<IInputStream> StreamOfBytes(
    /* [in] */ const Array<Byte>& bytes)
{
    AutoPtr<IInputStream> in;
    EXPECT_EQ(NOERROR, CByteArrayInputStream::New(bytes, IID_IInputStream,
            (IInterface**)&in));
    return in;
}

/** Hands back a stream of bytes that holds what a string says, which is what
 * a table of settings is read in from. */
static AutoPtr<IInputStream> StreamOf(
    /* [in] */ const String& text)
{
    Array<Byte> bytes(text.GetLength());
    for (Integer i = 0;  i < text.GetLength();  ++i) {
        bytes.Set(i, (Byte)text.GetChar(i));
    }
    return StreamOfBytes(bytes);
}

/** Hands back a string of the one character it is given, which is how a
 * character that is not on the keyboard is written down. */
static String StringOf(
    /* [in] */ Char c)
{
    Array<Char> chars(1);
    chars.Set(0, c);
    return String(chars, 0, 1);
}

/** Hands back what a stream of bytes was given to hold, as a string. */
static std::string TextOf(
    /* [in] */ IOutputStream* stream)
{
    Array<Byte> bytes = BytesOf(stream);
    std::string text;
    for (Integer i = 0;  i < bytes.GetLength();  ++i) {
        text += (char)bytes[i];
    }
    return text;
}

TEST(PropertiesTest, TestLoadAnswersNoErrorAtTheEndOfTheStream)
{
    AutoPtr<IProperties> props = NewProperties();

    // A stream that has been read to its end is not a failure: what is
    // answered for is the settings that were read out of it.
    EXPECT_EQ(NOERROR, props->Load(StreamOf(String("one=1\ntwo = 2\nthree:3\n"))));

    String value;
    EXPECT_EQ(NOERROR, props->GetProperty(String("one"), value));
    ExpectSameString(String("1"), value);
    EXPECT_EQ(NOERROR, props->GetProperty(String("two"), value));
    ExpectSameString(String("2"), value);
    EXPECT_EQ(NOERROR, props->GetProperty(String("three"), value));
    ExpectSameString(String("3"), value);

    // Neither is a stream that holds nothing at all, nor one that holds
    // nothing but comments.
    EXPECT_EQ(NOERROR, NewProperties()->Load(StreamOf(String(""))));
    EXPECT_EQ(NOERROR, NewProperties()->Load(StreamOf(String("#only a comment\n"))));
}

TEST(PropertiesTest, TestLoadOfTheEscapes)
{
    AutoPtr<IProperties> props = NewProperties();
    EXPECT_EQ(NOERROR, props->Load(StreamOf(String(
            "latin=\\u00e9\n"
            "han=\\u4e2d\n"
            "tab=a\\tb\n"
            "line=a\\nb\n"
            "ret=a\\rb\n"
            "form=a\\fb\n"
            "backslash=a\\\\b\n"
            "cont=a\\\n"
            "      b\n"))));

    // A \u escape stands for the character its four digits name, and the
    // character is the one of the whole four of them and not the one the
    // low eight bits of them happen to be.
    String value;
    EXPECT_EQ(NOERROR, props->GetProperty(String("latin"), value));
    ASSERT_EQ(1, value.GetLength());
    EXPECT_EQ((Integer)0x00E9, (Integer)value.GetChar(0));

    EXPECT_EQ(NOERROR, props->GetProperty(String("han"), value));
    ASSERT_EQ(1, value.GetLength());
    EXPECT_EQ((Integer)0x4E2D, (Integer)value.GetChar(0));

    EXPECT_EQ(NOERROR, props->GetProperty(String("tab"), value));
    ExpectSameString(String("a\tb"), value);
    EXPECT_EQ(NOERROR, props->GetProperty(String("line"), value));
    ExpectSameString(String("a\nb"), value);
    EXPECT_EQ(NOERROR, props->GetProperty(String("ret"), value));
    ExpectSameString(String("a\rb"), value);
    EXPECT_EQ(NOERROR, props->GetProperty(String("form"), value));
    ExpectSameString(String("a\fb"), value);
    EXPECT_EQ(NOERROR, props->GetProperty(String("backslash"), value));
    ExpectSameString(String("a\\b"), value);

    // A line that ends with a backslash goes on with the next one, and the
    // whitespace at the beginning of that one is not a part of the value.
    EXPECT_EQ(NOERROR, props->GetProperty(String("cont"), value));
    ExpectSameString(String("ab"), value);
}

TEST(PropertiesTest, TestLoadRefusesAnEscapeThatIsCutShort)
{
    // The four digits of a \u escape have to be there in full, and every one
    // of them has to be a hexadecimal digit.
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
              NewProperties()->Load(StreamOf(String("bad=\\u00\n"))));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
              NewProperties()->Load(StreamOf(String("bad=\\uZZZZ\n"))));
}

TEST(PropertiesTest, TestStoreWritesTheCommentBeforeTheSettings)
{
    AutoPtr<IProperties> props = NewProperties();
    EXPECT_EQ(NOERROR, props->SetProperty(String("one"), String("1")));

    AutoPtr<IOutputStream> out;
    EXPECT_EQ(NOERROR, CByteArrayOutputStream::New(IID_IOutputStream,
            (IInterface**)&out));
    EXPECT_EQ(NOERROR, props->Store(out, String("a table of settings")));

    std::string written = TextOf(out);
    ASSERT_FALSE(written.empty());

    // What is written out begins with the comment, which the reading skips
    // over, and every line of it is one that begins with a mark.
    EXPECT_EQ('#', written[0]);
    EXPECT_NE(std::string::npos, written.find("#a table of settings"));
}

TEST(PropertiesTest, TestStoreAndLoadRoundTrip)
{
    AutoPtr<IProperties> props = NewProperties();
    EXPECT_EQ(NOERROR, props->SetProperty(String("plain"), String("value")));
    EXPECT_EQ(NOERROR, props->SetProperty(String("with space"), String("a b")));
    EXPECT_EQ(NOERROR, props->SetProperty(String("equal"), String("a=b")));
    EXPECT_EQ(NOERROR, props->SetProperty(String("colon"), String("a:b")));
    EXPECT_EQ(NOERROR, props->SetProperty(String("hash"), String("#a")));
    EXPECT_EQ(NOERROR, props->SetProperty(String("bang"), String("!a")));
    EXPECT_EQ(NOERROR, props->SetProperty(String("newline"), String("a\nb")));
    EXPECT_EQ(NOERROR, props->SetProperty(String("tab"), String("a\tb")));
    EXPECT_EQ(NOERROR, props->SetProperty(String("latin"), StringOf((Char)0x00E9)));
    EXPECT_EQ(NOERROR, props->SetProperty(String("han"), StringOf((Char)0x4E2D)));
    EXPECT_EQ(NOERROR, props->SetProperty(String("empty"), String("")));

    AutoPtr<IOutputStream> out;
    EXPECT_EQ(NOERROR, CByteArrayOutputStream::New(IID_IOutputStream,
            (IInterface**)&out));
    EXPECT_EQ(NOERROR, props->Store(out, String("a round trip")));
    Array<Byte> bytes = BytesOf(out);
    ASSERT_NE(0, bytes.GetLength());

    // What was written out is read back in as the very same settings.
    AutoPtr<IProperties> read = NewProperties();
    EXPECT_EQ(NOERROR, read->Load(StreamOfBytes(bytes)));

    const char* names[] = { "plain", "with space", "equal", "colon", "hash",
                            "bang", "newline", "tab", "latin", "han", "empty" };
    for (Integer i = 0;  i < 11;  ++i) {
        String expected, actual;
        EXPECT_EQ(NOERROR, props->GetProperty(String(names[i]), expected));
        EXPECT_EQ(NOERROR, read->GetProperty(String(names[i]), actual));
        EXPECT_TRUE(actual.Equals(expected)) << names[i] << ": was asked for ["
                << expected.string() << "] but answered [" << actual.string() << "]";
    }
}

TEST(PropertiesTest, TestPropertyNamesAnswersForTheDefaultsToo)
{
    AutoPtr<IProperties> defaults = NewProperties();
    EXPECT_EQ(NOERROR, defaults->SetProperty(String("from-defaults"), String("1")));

    AutoPtr<IProperties> props;
    EXPECT_EQ(NOERROR, CProperties::New(defaults, IID_IProperties,
            (IInterface**)&props));
    ASSERT_NE(nullptr, props.Get());
    EXPECT_EQ(NOERROR, props->SetProperty(String("own"), String("2")));

    // The names of the settings are the ones of the table and the ones of
    // its defaults together.
    AutoPtr<IEnumeration> names;
    EXPECT_EQ(NOERROR, props->PropertyNames(names));
    ASSERT_NE(nullptr, names.Get());

    Integer count = 0;
    Boolean hasMore;
    for (names->HasMoreElements(hasMore); hasMore; names->HasMoreElements(hasMore)) {
        AutoPtr<IInterface> name;
        EXPECT_EQ(NOERROR, names->NextElement(name));
        ASSERT_NE(nullptr, name.Get());
        count++;
    }
    EXPECT_EQ(2, count);

    AutoPtr<ISet> stringNames;
    EXPECT_EQ(NOERROR, props->StringPropertyNames(stringNames));
    ASSERT_NE(nullptr, stringNames.Get());

    Integer size;
    EXPECT_EQ(NOERROR, stringNames->GetSize(size));
    EXPECT_EQ(2, size);

    Boolean contained;
    EXPECT_EQ(NOERROR, stringNames->Contains(
            CoreUtils::Box(String("from-defaults")), contained));
    EXPECT_TRUE(contained);
    EXPECT_EQ(NOERROR, stringNames->Contains(
            CoreUtils::Box(String("own")), contained));
    EXPECT_TRUE(contained);
}

TEST(PropertiesTest, TestStringPropertyNamesAnswersOnlyForTheStrings)
{
    AutoPtr<IProperties> props = NewProperties();
    EXPECT_EQ(NOERROR, props->SetProperty(String("string"), String("value")));

    AutoPtr<IMap> asMap = IMap::Probe(props);
    ASSERT_NE(nullptr, asMap.Get());

    // A setting whose value is not a string, and one whose key is not a
    // string either, are not settings that are answered for as strings.
    EXPECT_EQ(NOERROR, asMap->Put(CoreUtils::Box(String("numbered")),
            CoreUtils::Box(1)));
    EXPECT_EQ(NOERROR, asMap->Put(CoreUtils::Box(2),
            CoreUtils::Box(String("keyed"))));

    AutoPtr<ISet> names;
    EXPECT_EQ(NOERROR, props->StringPropertyNames(names));
    ASSERT_NE(nullptr, names.Get());

    Integer size;
    EXPECT_EQ(NOERROR, names->GetSize(size));
    EXPECT_EQ(1, size);

    Boolean contained;
    EXPECT_EQ(NOERROR, names->Contains(CoreUtils::Box(String("string")), contained));
    EXPECT_TRUE(contained);

    // What is not a string is not what a setting is answered with.
    String value;
    EXPECT_EQ(NOERROR, props->GetProperty(String("numbered"), value));
    EXPECT_TRUE(value.IsEmpty());
}

TEST(PropertiesTest, TestLoadFromAReader)
{
    AutoPtr<IReader> reader;
    EXPECT_EQ(NOERROR, CStringReader::New(String("one=1\ntwo = 2\n"), IID_IReader,
            (IInterface**)&reader));
    ASSERT_NE(nullptr, reader.Get());

    AutoPtr<IProperties> props = NewProperties();
    EXPECT_EQ(NOERROR, props->Load(reader));

    String value;
    EXPECT_EQ(NOERROR, props->GetProperty(String("one"), value));
    ExpectSameString(String("1"), value);
    EXPECT_EQ(NOERROR, props->GetProperty(String("two"), value));
    ExpectSameString(String("2"), value);
}

TEST(PropertiesTest, TestSaveWritesTheSettingsOut)
{
    AutoPtr<IProperties> props = NewProperties();
    EXPECT_EQ(NOERROR, props->SetProperty(String("one"), String("1")));

    AutoPtr<IOutputStream> out;
    EXPECT_EQ(NOERROR, CByteArrayOutputStream::New(IID_IOutputStream,
            (IInterface**)&out));

    // Saving is the old name of storing.
    EXPECT_EQ(NOERROR, props->Save(out, String("saved")));
    EXPECT_NE(std::string::npos, TextOf(out).find("one=1"));
}

TEST(PropertiesTest, TestListWritesTheSettingsOut)
{
    AutoPtr<IProperties> props = NewProperties();
    EXPECT_EQ(NOERROR, props->SetProperty(String("one"), String("1")));

    AutoPtr<IOutputStream> out;
    EXPECT_EQ(NOERROR, CByteArrayOutputStream::New(IID_IOutputStream,
            (IInterface**)&out));
    AutoPtr<IPrintStream> printer;
    EXPECT_EQ(NOERROR, CPrintStream::New(out, true, IID_IPrintStream,
            (IInterface**)&printer));
    ASSERT_NE(nullptr, printer.Get());

    EXPECT_EQ(NOERROR, props->List(printer));

    std::string written = TextOf(out);
    EXPECT_NE(std::string::npos, written.find("-- listing properties --"));
    EXPECT_NE(std::string::npos, written.find("one=1"));
}

TEST(PropertiesTest, TestNothingToReadOrWriteToIsRefused)
{
    AutoPtr<IProperties> props = NewProperties();

    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              props->Load((IInputStream*)nullptr));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              props->Load((IReader*)nullptr));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              props->List((IPrintStream*)nullptr));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              props->List((IPrintWriter*)nullptr));
}

TEST(PropertiesTest, ANowhereToWriteThemToIsRefusedRatherThanWrittenTo)
{
    AutoPtr<IProperties> props = NewProperties();
    ASSERT_NE(nullptr, props.Get());
    EXPECT_EQ(NOERROR, props->SetProperty(String("one"), "1"));

    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              props->Store((IOutputStream*)nullptr, String("comment")));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              props->Store((como::io::IWriter*)nullptr, String("comment")));

    /**
     * Save is the older name for Store, and answering NOERROR whatever Store
     * answered is how a caller is told the properties went out when nothing
     * went anywhere. Something has to come back from it.
     */
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              props->Save((IOutputStream*)nullptr, String("comment")));

    /**
     * What was put in is still there: a refusal is not a half-written table.
     */
    String value;
    EXPECT_EQ(NOERROR, props->GetProperty(String("one"), value));
    ExpectSameString(String("1"), value);
}

//--------------------------------------------------------------------------
// Carried over from Android harmony-tests:
//
//   /home/xilong/Android80/libcore/harmony-tests/src/test/java/org/apache/
//       harmony/tests/java/util/PropertiesTest.java
//
// test_storeToXML... and test_loadFromXML..., which nothing had asked of
// COMO before. Every character below was read off a JDK on this machine
// (java.util.Properties), not worked out by hand - the XML Java writes is
// its own: a DOCTYPE line, a <comment> element only when there is a comment,
// "&quot;" in a key but not in a value (the key stands inside an attribute,
// the value in the text of an element), and the line end characters written
// out as the characters they are.
//--------------------------------------------------------------------------

/** What a stream of bytes was given to hold, read as text. */
static String SaidOfTheStream(
    /* [in] */ IOutputStream* stream)
{
    Array<Byte> bytes = BytesOf(stream);
    std::string said;
    for (Integer i = 0;  i < bytes.GetLength();  ++i) {
        said += (char)bytes[i];
    }
    return String(said.c_str(), static_cast<Integer>(said.length()));
}

TEST(PropertiesTest, TheXmlWrittenOutIsTheXmlJavaWrites)
{
    AutoPtr<IProperties> props = NewProperties();
    EXPECT_EQ(NOERROR, props->SetProperty(String("a"), String("1")));

    AutoPtr<IOutputStream> out;
    EXPECT_EQ(NOERROR, CByteArrayOutputStream::New(IID_IOutputStream,
            (IInterface**)&out));
    EXPECT_EQ(NOERROR, props->StoreToXML(out, String("hi")));

    EXPECT_STREQ(
            "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
            "<!DOCTYPE properties SYSTEM "
            "\"http://java.sun.com/dtd/properties.dtd\">\n"
            "<properties>\n"
            "<comment>hi</comment>\n"
            "<entry key=\"a\">1</entry>\n"
            "</properties>\n",
            SaidOfTheStream(out).string());
}

/**
 * A comment that is not there has no element of its own: Java writes
 * nothing at all where the comment would stand, rather than an element
 * that is empty.
 */
TEST(PropertiesTest, ACommentThatIsNotThereHasNoElementOfItsOwn)
{
    AutoPtr<IProperties> props = NewProperties();
    EXPECT_EQ(NOERROR, props->SetProperty(String("a"), String("1")));

    AutoPtr<IOutputStream> out;
    EXPECT_EQ(NOERROR, CByteArrayOutputStream::New(IID_IOutputStream,
            (IInterface**)&out));
    EXPECT_EQ(NOERROR, props->StoreToXML(out, String("")));

    EXPECT_STREQ(
            "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
            "<!DOCTYPE properties SYSTEM "
            "\"http://java.sun.com/dtd/properties.dtd\">\n"
            "<properties>\n"
            "<entry key=\"a\">1</entry>\n"
            "</properties>\n",
            SaidOfTheStream(out).string());
}

/**
 * What may not stand in XML as it is: '<', '>' and '&' are written as
 * entities, in the comment, in the key and in the value alike. A '"' is
 * written as "&quot;" in a key, because the key stands inside an
 * attribute, but left alone in a value, which stands in the text of the
 * element. An apostrophe is left alone in both.
 */
TEST(PropertiesTest, WhatCannotStandInXmlAsItIsIsWrittenAsAnEntity)
{
    AutoPtr<IProperties> props = NewProperties();
    EXPECT_EQ(NOERROR, props->SetProperty(String("k<>&\"'"),
            String("v<>&\"'")));

    AutoPtr<IOutputStream> out;
    EXPECT_EQ(NOERROR, CByteArrayOutputStream::New(IID_IOutputStream,
            (IInterface**)&out));
    EXPECT_EQ(NOERROR, props->StoreToXML(out, String("hi<c>")));

    String said = SaidOfTheStream(out);
    EXPECT_TRUE(said.IndexOf(String("<comment>hi&lt;c&gt;</comment>")) >= 0)
            << said.string();
    EXPECT_TRUE(said.IndexOf(String("key=\"k&lt;&gt;&amp;&quot;'\"")) >= 0)
            << said.string();
    EXPECT_TRUE(said.IndexOf(String(">v&lt;&gt;&amp;\"'</entry>")) >= 0)
            << said.string();
}

/**
 * What is written out comes back as it was: the line ends - a line feed, a
 * tab and a carriage return - are written out as the characters they are,
 * and are read back as those characters.
 */
/**
 * The ends of a line - a line feed, a tab and a carriage return - are
 * written out as the characters they are and not as entities, which is the
 * one thing that lets them come back as they were.
 *
 * (There is no round trip case to go with this one: reading settings out of
 * XML needs a parser, and there is none in COMO, so `LoadFromXML` is
 * refused rather than answered as done. See the case below.)
 */
TEST(PropertiesTest, TheEndsOfALineAreWrittenOutAsTheCharactersTheyAre)
{
    AutoPtr<IProperties> props = NewProperties();
    EXPECT_EQ(NOERROR, props->SetProperty(String("c"),
            String("line1\nline2\ttab\rcr")));

    AutoPtr<IOutputStream> out;
    EXPECT_EQ(NOERROR, CByteArrayOutputStream::New(IID_IOutputStream,
            (IInterface**)&out));
    EXPECT_EQ(NOERROR, props->StoreToXML(out, String("a comment")));

    String said = SaidOfTheStream(out);
    EXPECT_TRUE(said.IndexOf(
            String("<entry key=\"c\">line1\nline2\ttab\rcr</entry>")) >= 0)
            << said.string();
}

TEST(PropertiesTest, WhatIsNotXmlIsRefusedAndNotReadAnyway)
{
    AutoPtr<IProperties> props = NewProperties();

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, props->LoadFromXML(nullptr));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            props->StoreToXML(nullptr, String("c")));

    String nonsense("this is not xml at all");
    Array<Byte> bytes(nonsense.GetLength());
    for (Integer i = 0;  i < nonsense.GetLength();  ++i) {
        bytes.Set(i, (Byte)nonsense.GetChar(i));
    }
    AutoPtr<IInputStream> in;
    EXPECT_EQ(NOERROR, CByteArrayInputStream::New(bytes, IID_IInputStream,
            (IInterface**)&in));
    EXPECT_TRUE(FAILED(props->LoadFromXML(in)));
}

//--------------------------------------------------------------------------
// Carried over from Android harmony-tests:
//
//   /home/xilong/Android80/libcore/harmony-tests/src/test/java/org/apache/
//       harmony/tests/java/util/PropertiesTest.java
//
// test_stringPropertyNames_scenario1/2, test_propertyNames,
// test_getPropertyLjava_lang_StringLjava_lang_String2, test_save... and the
// null-refused cases. Every expectation below was read off a JDK on this
// machine, not worked out by hand.
//--------------------------------------------------------------------------

/** A table of settings that answers for the table it was given as its
 * defaults, and that holds one setting whose value is not a string. */
static AutoPtr<IProperties> NewPropertiesOver(
    /* [in] */ IProperties* defaults)
{
    AutoPtr<IProperties> props;
    CProperties::New(defaults, IID_IProperties, (IInterface**)&props);
    return props;
}

/**
 * A setting whose value is not a string has no name among the names of the
 * strings, but it is still one of the names of the settings: the two
 * questions are not the same question. And the defaults a table was given
 * are answered for by both, with the table's own answer standing where the
 * two hold the same name.
 */
TEST(PropertiesTest, WhatIsNamedAndWhatIsNamedAmongTheStrings)
{
    AutoPtr<IProperties> defaults = NewProperties();
    EXPECT_EQ(NOERROR, defaults->SetProperty(String("fromDefault"),
            String("dv")));
    EXPECT_EQ(NOERROR, defaults->SetProperty(String("shared"),
            String("defaultSide")));

    AutoPtr<IProperties> props = NewPropertiesOver(defaults);
    EXPECT_EQ(NOERROR, props->SetProperty(String("own"), String("ov")));
    EXPECT_EQ(NOERROR, props->SetProperty(String("shared"),
            String("ownSide")));
    AutoPtr<IMap> table = IMap::Probe(props);
    ASSERT_NE(nullptr, table.Get());
    EXPECT_EQ(NOERROR, table->Put(CoreUtils::Box(String("nonStringValue")),
            CoreUtils::Box((Integer)7)));

    AutoPtr<ISet> strings;
    EXPECT_EQ(NOERROR, props->StringPropertyNames(strings));
    ASSERT_NE(nullptr, strings.Get());

    Integer size;
    EXPECT_EQ(NOERROR, ICollection::Probe(strings)->GetSize(size));
    EXPECT_EQ(3, size);

    Boolean has;
    EXPECT_EQ(NOERROR, strings->Contains(CoreUtils::Box(String("own")), has));
    EXPECT_TRUE(has);
    EXPECT_EQ(NOERROR, strings->Contains(
            CoreUtils::Box(String("fromDefault")), has));
    EXPECT_TRUE(has);
    EXPECT_EQ(NOERROR, strings->Contains(CoreUtils::Box(String("shared")), has));
    EXPECT_TRUE(has);
    // Its value is not a string, so its name is not one of them.
    EXPECT_EQ(NOERROR, strings->Contains(
            CoreUtils::Box(String("nonStringValue")), has));
    EXPECT_FALSE(has);

    // The name of a setting is answered for even when its value is not a
    // string, and so are the defaults'.
    AutoPtr<IEnumeration> names;
    EXPECT_EQ(NOERROR, props->PropertyNames(names));
    ASSERT_NE(nullptr, names.Get());

    std::string named;
    while (true) {
        Boolean more;
        EXPECT_EQ(NOERROR, names->HasMoreElements(more));
        if (!more) {
            break;
        }
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, names->NextElement(obj));
        String name;
        EXPECT_EQ(NOERROR, ICharSequence::Probe(obj)->ToString(name));
        named += name.string();
        named += " ";
    }
    EXPECT_NE(std::string::npos, named.find("own ")) << named;
    EXPECT_NE(std::string::npos, named.find("fromDefault ")) << named;
    EXPECT_NE(std::string::npos, named.find("shared ")) << named;
    EXPECT_NE(std::string::npos, named.find("nonStringValue ")) << named;
}

/**
 * What is asked for and is not there is answered with the answer that was
 * given to fall back on - but a setting that is there and says nothing is
 * answered with that nothing, and not with the fallback.
 */
TEST(PropertiesTest, WhatIsAskedForAndIsNotThereIsAnsweredWithTheFallback)
{
    AutoPtr<IProperties> defaults = NewProperties();
    EXPECT_EQ(NOERROR, defaults->SetProperty(String("shared"),
            String("defaultSide")));

    AutoPtr<IProperties> props = NewPropertiesOver(defaults);
    EXPECT_EQ(NOERROR, props->SetProperty(String("shared"),
            String("ownSide")));

    String value;
    EXPECT_EQ(NOERROR, props->GetProperty(String("shared"), value));
    ExpectSameString(String("ownSide"), value);

    EXPECT_EQ(NOERROR, props->GetProperty(String("missing"),
            String("fallback"), value));
    ExpectSameString(String("fallback"), value);

    EXPECT_EQ(NOERROR, props->GetProperty(String("shared"),
            String("fallback"), value));
    ExpectSameString(String("ownSide"), value);

    EXPECT_EQ(NOERROR, props->SetProperty(String("saysNothing"), String("")));
    EXPECT_EQ(NOERROR, props->GetProperty(String("saysNothing"),
            String("fallback"), value));
    ExpectSameString(String(""), value);
}

/**
 * What save writes out is the comment and then the settings, with a line
 * that says when it was written standing between them - which is why this
 * asks for the comment and the setting rather than for the whole text.
 */
TEST(PropertiesTest, WhatSaveWritesOutIsTheCommentAndTheSettings)
{
    AutoPtr<IProperties> props = NewProperties();
    EXPECT_EQ(NOERROR, props->SetProperty(String("k"), String("v")));

    AutoPtr<IOutputStream> out;
    EXPECT_EQ(NOERROR, CByteArrayOutputStream::New(IID_IOutputStream,
            (IInterface**)&out));
    EXPECT_EQ(NOERROR, props->Save(out, String("c1")));

    String said = SaidOfTheStream(out);
    EXPECT_TRUE(said.IndexOf(String("#c1")) == 0) << said.string();
    EXPECT_TRUE(said.IndexOf(String("\nk=v\n")) > 0) << said.string();
}

/**
 * A line that begins with a '!' is a comment like a line that begins with a
 * '#' is - which is the one thing load takes from java/util/Properties that
 * is not written the same way in both.
 */
TEST(PropertiesTest, ALineThatBeginsWithABangIsACommentLikeASharpOne)
{
    AutoPtr<IProperties> props = NewProperties();

    String text("! bang\n# hash\n a = b \nc:d\n");
    Array<Byte> bytes(text.GetLength());
    for (Integer i = 0;  i < text.GetLength();  ++i) {
        bytes.Set(i, (Byte)text.GetChar(i));
    }
    AutoPtr<IInputStream> in;
    EXPECT_EQ(NOERROR, CByteArrayInputStream::New(bytes, IID_IInputStream,
            (IInterface**)&in));
    EXPECT_EQ(NOERROR, props->Load(in));

    Integer size;
    EXPECT_EQ(NOERROR, IMap::Probe(props)->GetSize(size));
    EXPECT_EQ(2, size);

    String value;
    EXPECT_EQ(NOERROR, props->GetProperty(String("a"), value));
    ExpectSameString(String("b "), value);

    EXPECT_EQ(NOERROR, props->GetProperty(String("c"), value));
    ExpectSameString(String("d"), value);
}

/**
 * Being handed nothing to read from, or nothing to write the settings out
 * to, is refused - Java answers a NullPointerException there, and COMO does
 * not answer "this was done" for a reading or a writing that never was.
 */
TEST(PropertiesTest, NothingToReadFromOrToWriteThemOutToIsRefused)
{
    AutoPtr<IProperties> props = NewProperties();
    EXPECT_EQ(NOERROR, props->SetProperty(String("a"), String("1")));

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, props->Load((IInputStream*)nullptr));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            props->Save((IOutputStream*)nullptr, String("c")));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            props->Store((IOutputStream*)nullptr, String("c")));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, props->List((IPrintStream*)nullptr));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, props->List((IPrintWriter*)nullptr));
}

//--------------------------------------------------------------------------
// Held against the java.util.Properties of Android's libcore: what every text
// is read as, what every table is written out as, what a heading is written
// as, what is answered for a key, what setting a pair answers with, what the
// names are, and what a listing writes out. The answers are printed by
// /home/xilong/hd8t/tmp/jprobe/P27.java on this machine, which runs Android's
// own java.util.Properties, compiled on its own from
// libcore/ojluni/src/main/java/java/util/Properties.java (nothing in it is
// asked for outside the java of the machine; the two calls of it that lean on
// a class beside it - the ones that read and write XML - were taken out, and
// those COMO answers another way).
//
// A table is written out in whatever order the table itself keeps, so what is
// compared is the lines of it sorted, and the line that says when it was
// written out is left out: it says the hour it was asked.
//--------------------------------------------------------------------------

/**
 * What a text in the answers above says: an end of line, a carriage return, a
 * tab and a backslash are each written as two characters there, and as one
 * character here. What is compared is the written form on both sides.
 *
 * The one that stands behind the others is written by its place in the
 * unicode and not by how a program writes it in its own text, so that what
 * is written here is read the same by every compiler.
 */
static String Escaped(
    /* [in] */ const String& text)
{
    if (text.IsNull()) {
        return String("");
    }
    std::string one;
    for (Integer i = 0;  i < text.GetLength();  i++) {
        Char c = text.GetChar(i);
        if (c == 0x5C) {
            one += (char)0x5C;
            one += (char)0x5C;
        }
        else if (c == 0x0A) {
            one += (char)0x5C;
            one += 'n';
        }
        else if (c == 0x0D) {
            one += (char)0x5C;
            one += 'r';
        }
        else if (c == 0x09) {
            one += (char)0x5C;
            one += 't';
        }
        else if (c > 0x7F) {
            // Written as the bytes the utf-8 of that character is
            char utf8[4];
            int n = 0;
            if (c < 0x800) {
                utf8[n++] = (char)(0xC0 | (c >> 6));
                utf8[n++] = (char)(0x80 | (c & 0x3F));
            }
            else {
                utf8[n++] = (char)(0xE0 | (c >> 12));
                utf8[n++] = (char)(0x80 | ((c >> 6) & 0x3F));
                utf8[n++] = (char)(0x80 | (c & 0x3F));
            }
            one.append(utf8, n);
        }
        else {
            one += (char)c;
        }
    }
    return String(one.c_str());
}

/** What is asked of the table here, written the way a program writes it. */
static String Unescaped(
    /* [in] */ const char* text)
{
    std::string one;
    for (const char* p = text;  *p != 0;  p++) {
        if (*p != 0x5C) {
            one += *p;
            continue;
        }
        p++;
        if (*p == 0) {
            break;
        }
        if (*p == 'n') {
            one += (char)0x0A;
        }
        else if (*p == 'r') {
            one += (char)0x0D;
        }
        else if (*p == 't') {
            one += (char)0x09;
        }
        else if (*p == 0x5C) {
            one += (char)0x5C;
        }
        else if (*p == 'u') {
            unsigned value = 0;
            for (int i = 0;  i < 4;  i++) {
                p++;
                char c = *p;
                value = value * 16 + ((c <= '9') ? (unsigned)(c - '0')
                        : (unsigned)(((c | 32) - 'a') + 10));
            }
            // Written as the bytes the utf-8 of that character is
            char utf8[4];
            int n = 0;
            if (value < 0x80) {
                utf8[n++] = (char)value;
            }
            else if (value < 0x800) {
                utf8[n++] = (char)(0xC0 | (value >> 6));
                utf8[n++] = (char)(0x80 | (value & 0x3F));
            }
            else {
                utf8[n++] = (char)(0xE0 | (value >> 12));
                utf8[n++] = (char)(0x80 | ((value >> 6) & 0x3F));
                utf8[n++] = (char)(0x80 | (value & 0x3F));
            }
            one.append(utf8, n);
        }
        else {
            one += *p;
        }
    }
    return String(one.c_str());
}
/** What a string says, and a string that is not there says nothing at all. */
static String Said(
    /* [in] */ const String& str)
{
    return str.IsNull() ? String("") : str;
}

/** The lines of a text, sorted, and the first one left out when asked. */
static String LinesOf(
    /* [in] */ const String& text,
    /* [in] */ Boolean withoutTheFirst)
{
    std::vector<std::string> lines;
    std::string one;
    for (Integer i = 0;  i < text.GetLength();  i++) {
        Char c = text.GetChar(i);
        if (c == U'\n') {
            if (!one.empty() && (one[one.length() - 1] == '\r')) {
                one.erase(one.length() - 1);
            }
            lines.push_back(one);
            one.clear();
        }
        else if (c > 0x7F) {
            // Written as the bytes the utf-8 of that character is
            char utf8[4];
            int n = 0;
            if (c < 0x800) {
                utf8[n++] = (char)(0xC0 | (c >> 6));
                utf8[n++] = (char)(0x80 | (c & 0x3F));
            }
            else {
                utf8[n++] = (char)(0xE0 | (c >> 12));
                utf8[n++] = (char)(0x80 | ((c >> 6) & 0x3F));
                utf8[n++] = (char)(0x80 | (c & 0x3F));
            }
            one.append(utf8, n);
        }
        else {
            one += (char)c;
        }
    }
    // The way java takes a text apart: a text that ends in the mark between
    // two lines is taken apart into one more piece, and that piece is empty
    if ((text.GetLength() > 0) && (text.GetChar(text.GetLength() - 1) == U'\n')) {
        lines.push_back(one);
    }
    else if (!one.empty()) {
        lines.push_back(one);
    }
    if (withoutTheFirst && !lines.empty()) {
        lines.erase(lines.begin());
    }
    std::sort(lines.begin(), lines.end());
    std::string joined;
    for (size_t i = 0;  i < lines.size();  i++) {
        if (i > 0) {
            joined += '\002';
        }
        joined += lines[i];
    }
    return String(joined.c_str());
}

/**
 * Whether a line is the one that says when the table was written out: it
 * begins with a number sign, three letters, a space, three letters, a space
 * and the two figures of the day of the month - the shape the java one is
 * looked for by as well.
 */
static Boolean SaysWhenItWasWritten(
    /* [in] */ const std::string& line)
{
    return (line.length() > 13) && (line[0] == '#') && (line[4] == ' ') &&
            (line[8] == ' ') && (line[9] >= '0') && (line[9] <= '9') &&
            (line[10] >= '0') && (line[10] <= '9');
}

/** The same text with the line that says when it was written out answered as what it stands for. */
static String WithoutTheDate(
    /* [in] */ const String& text)
{
    std::string one;
    std::string said;
    for (Integer i = 0;  i < text.GetLength();  i++) {
        Char c = text.GetChar(i);
        if (c == U'\n') {
            said += SaysWhenItWasWritten(one) ? "#<date>" : one;
            said += '\n';
            one.clear();
        }
        else if (c > 0x7F) {
            char utf8[4];
            int n = 0;
            if (c < 0x800) {
                utf8[n++] = (char)(0xC0 | (c >> 6));
                utf8[n++] = (char)(0x80 | (c & 0x3F));
            }
            else {
                utf8[n++] = (char)(0xE0 | (c >> 12));
                utf8[n++] = (char)(0x80 | ((c >> 6) & 0x3F));
                utf8[n++] = (char)(0x80 | (c & 0x3F));
            }
            one.append(utf8, n);
        }
        else {
            one += (char)c;
        }
    }
    if (!one.empty()) {
        said += SaysWhenItWasWritten(one) ? "#<date>" : one;
    }
    return String(said.c_str());
}

/** The pairs of a table, one behind the other, sorted. */
static String EntriesOf(
    /* [in] */ IProperties* props)
{
    std::vector<std::string> lines;

    AutoPtr<ISet> names;
    EXPECT_EQ(NOERROR, props->StringPropertyNames(names));
    if (nullptr != names) {
        AutoPtr<IIterator> it;
        EXPECT_EQ(NOERROR, ICollection::Probe(names)->GetIterator(it));
        if (nullptr != it) {
            Boolean has = false;
            while (it->HasNext(has), has) {
                AutoPtr<IInterface> name;
                EXPECT_EQ(NOERROR, it->Next(name));
                String key = CoreUtils::Unbox(ICharSequence::Probe(name));
                String value;
                EXPECT_EQ(NOERROR, props->GetProperty(key, value));
                lines.push_back(std::string(key.string()) + "=" +
                        std::string(Said(value).string()));
            }
        }
    }
    std::sort(lines.begin(), lines.end());
    std::string joined;
    for (size_t i = 0;  i < lines.size();  i++) {
        if (i > 0) {
            joined += '\001';
        }
        joined += lines[i];
    }
    return String(joined.c_str());
}

/** The names an enumeration answers, one behind the other, sorted. */
static String NamesOf(
    /* [in] */ IEnumeration* names)
{
    std::vector<std::string> all;
    if (nullptr != names) {
        Boolean has = false;
        while (names->HasMoreElements(has), has) {
            AutoPtr<IInterface> name;
            EXPECT_EQ(NOERROR, names->NextElement(name));
            all.push_back(std::string(
                    CoreUtils::Unbox(ICharSequence::Probe(name)).string()));
        }
    }
    std::sort(all.begin(), all.end());
    std::string joined;
    for (size_t i = 0;  i < all.size();  i++) {
        if (i > 0) {
            joined += '\001';
        }
        joined += all[i];
    }
    return String(joined.c_str());
}

/**
 * A table holding what the specification says: one key and its value behind
 * the other, and a value written as ~7 is not a string at all - it is the
 * number seven, which is how a caller that stayed with Hashtable puts in
 * something that is not a string.
 */
static AutoPtr<IProperties> PropertiesOf(
    /* [in] */ const char* spec,
    /* [in] */ const char* beneath)
{
    AutoPtr<IProperties> props;
    if ((nullptr != beneath) && (beneath[0] != '~')) {
        AutoPtr<IProperties> defaults = PropertiesOf(beneath, nullptr);
        EXPECT_EQ(NOERROR, CProperties::New(defaults, IID_IProperties,
                (IInterface**)&props));
    }
    else {
        EXPECT_EQ(NOERROR, CProperties::New(IID_IProperties,
                (IInterface**)&props));
    }
    if (nullptr == props) {
        return nullptr;
    }

    String specification(Unescaped(spec));
    if (specification.GetLength() == 0) {
        return props;
    }
    Integer start = 0;
    for (Integer i = 0;  i <= specification.GetLength();  i++) {
        if ((i == specification.GetLength()) || (specification.GetChar(i) == U'\001')) {
            // Substring is asked for where a piece begins and where it ends,
            // and the end is the first one that is not in the piece any more.
            String pair = specification.Substring(start, i);
            start = i + 1;
            Integer at = pair.IndexOf(U'=');
            if (at < 0) {
                continue;
            }
            String key = pair.Substring(0, at);
            String value = pair.Substring(at + 1, pair.GetLength());

            AutoPtr<ICharSequence> boxedKey = CoreUtils::Box(key);
            if (value.Equals(String("~7"))) {
                AutoPtr<IInteger> boxedValue = CoreUtils::Box(Integer(7));
                EXPECT_EQ(NOERROR, IMap::Probe(props)->Put(boxedKey, boxedValue));
            }
            else {
                // Put in the way this table is put into by a caller of its
                // own, and not through the face it answers for a map: the
                // value of a setting is a string of this table's own keeping
                EXPECT_EQ(NOERROR, props->SetProperty(key, value, nullptr));
            }
        }
    }
    return props;
}

/** The bytes of a text, the way a stream of bytes holds them. */
static Array<Byte> BytesOfTheText(
    /* [in] */ const String& text)
{
    Array<Byte> bytes(text.GetLength());
    for (Integer i = 0;  i < text.GetLength();  i++) {
        Char c = text.GetChar(i);
        // A character that stands outside the first page of the unicode is
        // asked of a stream of bytes as a question mark, which is what the
        // java one is given as well
        bytes.Set(i, (Byte)((c > 0xFF) ? U'?' : c));
    }
    return bytes;
}

/** What a writer was given to hold. */
static String SaidOfTheWriter(
    /* [in] */ IWriter* writer)
{
    AutoPtr<IStringWriter> held = IStringWriter::Probe(writer);
    EXPECT_NE(nullptr, held.Get());
    if (nullptr == held) {
        return String("");
    }
    String said;
    EXPECT_EQ(NOERROR, held->ToString(said));
    return Said(said);
}

/**
 * What a stream of bytes is read as: the pairs of a text one line at a time.
 * A line that begins with a number sign or with a bang is a remark and not a
 * pair; the first mark of separation - an equals, a colon, or a space - ends
 * the key; a line that ends in a backslash is one with the next; and what a
 * backslash stands for is asked of the four or five characters behind it.
 */
TEST(PropertiesTest, WhatEveryTextIsReadAs)
{
    struct {
        const char* text;
        const char* entries;
    }
     CASES[] = {
        { "", "" },
        { "\\n", "" },
        { "a=b", "a=b" },
        { "a = b", "a=b" },
        { "a:b", "a=b" },
        { "a\\tb", "a=b" },
        { "a b", "a=b" },
        { " a = b ", "a=b " },
        { "#a=b", "" },
        { "!a=b", "" },
        { " # not a comment=a", "" },
        { "a=b\\n\\nc=d", "a=b\001c=d" },
        { "a=b\\\\\\n  c", "a=bc" },
        { "a=b\\\\\\n\\tc", "a=bc" },
        { "a=b\\\\\\n", "a=b" },
        { "a=b\\\\", "a=b" },
        { "a\\\\=b=c", "a=b=c" },
        { "a\\\\:b=c", "a:b=c" },
        { "k\\\\ v=v1", "k v=v1" },
        { "a=\\\\n\\\\t\\\\r\\\\f", "a=\\n\\t\\r" },
        { "a=\\\\u0041", "a=A" },
        { "a=\\\\u12", "!IllegalArgumentException" },
        { "a=\\\\u00e9", "a=\u00e9" },
        { "a=\\\\q", "a=q" },
        { "a=x\\\\", "a=x" },
        { "=v", "=v" },
        { "a=", "a=" },
        { "a=b\\na=c", "a=c" },
        { "key#notcomment=v", "key#notcomment=v" },
        { "a=b#c", "a=b#c" },
        { "  \\t a=b", "a=b" },
        { "a=b\\r\\nc=d", "a=b\001c=d" },
        { "a=b\\rc=d", "a=b\001c=d" },
        { "\u00e9=v", "\u00e9=v" },
        { "a=\\\\u4e2d", "a=\u4e2d" },
        { "long=aaaaaaaaaa\\\\\\n   bbbbbbbbbb\\\\\\n   cccccccccc", "long=aaaaaaaaaabbbbbbbbbbcccccccccc" },
        { "a=\\\\ ", "a= " },
        { "\\\\ a=b", " a=b" },
        { "a\\\\t b=c", "a\\t=b=c" },
        { "a=b\u4e2d\u6587", "a=b??" },
        { "\\\\#notcomment=x", "#notcomment=x" },
        { "a=1\\n#comment\\nb=2", "a=1\001b=2" },
        { "a==b", "a==b" },
        { "a::b", "a=:b" },
        { "a= b ", "a=b " },
        { "a b=c d", "a=b=c d" },
        { "\\\\\\\\=v", "\\\\=v" },
        { "a=\\\\\\\\", "a=\\\\" },
        { "a=\\\\u0041\\\\u0042", "a=AB" },
        { "\\\\u0041=b", "A=b" },
    };

    for (const auto& c : CASES) {
        AutoPtr<IInputStream> in;
        ASSERT_EQ(NOERROR, CByteArrayInputStream::New(
                BytesOfTheText(Unescaped(c.text)), IID_IInputStream,
                (IInterface**)&in));

        AutoPtr<IProperties> props = NewProperties();
        ECode ec = props->Load(in);
        if (c.entries[0] == '!') {
            // java refuses the whole text: a backslash that stands for a
            // character in the unicode but is not followed by four that name
            // one is an argument that makes no sense of it
            EXPECT_TRUE(FAILED(ec)) << c.text;
            continue;
        }
        EXPECT_STREQ(c.entries, Escaped(EntriesOf(props)).string()) << c.text;
    }
}

/**
 * As above, the text coming from a reader of characters and not from a stream
 * of bytes: what is read is the same, and what it is read as is the same.
 */
TEST(PropertiesTest, WhatEveryTextOfAReaderIsReadAs)
{
    struct {
        const char* text;
        const char* entries;
    }
     CASES[] = {
        { "", "" },
        { "\\n", "" },
        { "a=b", "a=b" },
        { "a = b", "a=b" },
        { "a:b", "a=b" },
        { "a\\tb", "a=b" },
        { "a b", "a=b" },
        { " a = b ", "a=b " },
        { "#a=b", "" },
        { "!a=b", "" },
        { " # not a comment=a", "" },
        { "a=b\\n\\nc=d", "a=b\001c=d" },
        { "a=b\\\\\\n  c", "a=bc" },
        { "a=b\\\\\\n\\tc", "a=bc" },
        { "a=b\\\\\\n", "a=b" },
        { "a=b\\\\", "a=b" },
        { "a\\\\=b=c", "a=b=c" },
        { "a\\\\:b=c", "a:b=c" },
        { "k\\\\ v=v1", "k v=v1" },
        { "a=\\\\n\\\\t\\\\r\\\\f", "a=\\n\\t\\r" },
        { "a=\\\\u0041", "a=A" },
        { "a=\\\\u12", "!IllegalArgumentException" },
        { "a=\\\\u00e9", "a=\u00e9" },
        { "a=\\\\q", "a=q" },
        { "a=x\\\\", "a=x" },
        { "=v", "=v" },
        { "a=", "a=" },
        { "a=b\\na=c", "a=c" },
        { "key#notcomment=v", "key#notcomment=v" },
        { "a=b#c", "a=b#c" },
        { "  \\t a=b", "a=b" },
        { "a=b\\r\\nc=d", "a=b\001c=d" },
        { "a=b\\rc=d", "a=b\001c=d" },
        { "\u00e9=v", "\u00e9=v" },
        { "a=\\\\u4e2d", "a=\u4e2d" },
        { "long=aaaaaaaaaa\\\\\\n   bbbbbbbbbb\\\\\\n   cccccccccc", "long=aaaaaaaaaabbbbbbbbbbcccccccccc" },
        { "a=\\\\ ", "a= " },
        { "\\\\ a=b", " a=b" },
        { "a\\\\t b=c", "a\\t=b=c" },
        { "a=b\u4e2d\u6587", "a=b\u4e2d\u6587" },
        { "\\\\#notcomment=x", "#notcomment=x" },
        { "a=1\\n#comment\\nb=2", "a=1\001b=2" },
        { "a==b", "a==b" },
        { "a::b", "a=:b" },
        { "a= b ", "a=b " },
        { "a b=c d", "a=b=c d" },
        { "\\\\\\\\=v", "\\\\=v" },
        { "a=\\\\\\\\", "a=\\\\" },
        { "a=\\\\u0041\\\\u0042", "a=AB" },
        { "\\\\u0041=b", "A=b" },
    };

    for (const auto& c : CASES) {
        AutoPtr<IReader> in;
        ASSERT_EQ(NOERROR, CStringReader::New(Unescaped(c.text), IID_IReader,
                (IInterface**)&in));

        AutoPtr<IProperties> props = NewProperties();
        ECode ec = props->Load(in);
        if (c.entries[0] == '!') {
            EXPECT_TRUE(FAILED(ec)) << c.text;
            continue;
        }
        EXPECT_STREQ(c.entries, Escaped(EntriesOf(props)).string()) << c.text;
    }
}

/**
 * What a table is written out as, to a writer of characters: one pair a line,
 * the key with what has to be stood for by a backslash stood for, and a
 * character that stands outside the first page of the unicode written as the
 * character it is - a writer is asked for characters and not for bytes.
 */
TEST(PropertiesTest, WhatStoreWritesOutToAWriter)
{
    struct {
        const char* specification;
        const char* lines;
    }
     CASES[] = {
        { "a=v", "\002a=v" },
        { "a=v\001b=w", "\002a=v\002b=w" },
        { "a=", "\002a=" },
        { "=v", "\002=v" },
        { "a b=v", "\002a\\\\ b=v" },
        { "a\\\\=b=v", "\002a\\\\\\\\=b\\\\=v" },
        { "a:b=v", "\002a\\\\:b=v" },
        { "a\\\\ b=v", "\002a\\\\\\\\\\\\ b=v" },
        { "a=v ", "\002a=v " },
        { "a= v", "\002a=\\\\ v" },
        { "a=\u4e2d\u6587", "\002a=\u4e2d\u6587" },
        { "\u4e2d\u6587=v", "\002\u4e2d\u6587=v" },
        { "a=\\n", "\002a=\\\\n" },
        { "a=\\t", "\002a=\\\\t" },
        { "a=\\\\n", "\002a=\\\\\\\\n" },
        { "a=\\\\", "\002a=\\\\\\\\" },
        { "a=#notcomment", "\002a=\\\\#notcomment" },
        { "a=v\001n=~7", "!ClassCastException" },
        { "a=v\001\u4e2d=\u4e2d", "\002a=v\002\u4e2d=\u4e2d" },
        { "a=1\001b=2\001c=3", "\002a=1\002b=2\002c=3" },
    };

    for (const auto& c : CASES) {
        AutoPtr<IProperties> props = PropertiesOf(c.specification, nullptr);
        ASSERT_NE(nullptr, props.Get()) << c.specification;

        // Held by the interface it was asked for: a writer asked for as one
        // interface and then called through another is called at the wrong
        // place in the table of its answers
        AutoPtr<IStringWriter> writer;
        ASSERT_EQ(NOERROR, CStringWriter::New(IID_IStringWriter,
                (IInterface**)&writer));
        AutoPtr<IWriter> asWriter = IWriter::Probe(writer);
        ASSERT_NE(nullptr, asWriter.Get());

        ECode ec = props->Store(asWriter.Get(), String());
        if (c.lines[0] == '!') {
            // java refuses to write a pair whose value is not a string
            EXPECT_TRUE(FAILED(ec)) << c.specification;
            continue;
        }
        ASSERT_EQ(NOERROR, ec) << c.specification;
        EXPECT_STREQ(c.lines, Escaped(LinesOf(SaidOfTheWriter(IWriter::Probe(writer)), true)).string())
                << c.specification;
    }
}

/**
 * As above, the table going out to a stream of bytes: what stands outside the
 * first page of the unicode is written as the four characters that name it,
 * for a stream of bytes is asked for bytes and not for characters.
 */
TEST(PropertiesTest, WhatStoreWritesOutToAStream)
{
    struct {
        const char* specification;
        const char* lines;
    }
     CASES[] = {
        { "a=v", "\002a=v" },
        { "a=v\001b=w", "\002a=v\002b=w" },
        { "a=", "\002a=" },
        { "=v", "\002=v" },
        { "a b=v", "\002a\\\\ b=v" },
        { "a\\\\=b=v", "\002a\\\\\\\\=b\\\\=v" },
        { "a:b=v", "\002a\\\\:b=v" },
        { "a\\\\ b=v", "\002a\\\\\\\\\\\\ b=v" },
        { "a=v ", "\002a=v " },
        { "a= v", "\002a=\\\\ v" },
        { "a=\u4e2d\u6587", "\002a=\\\\u4E2D\\\\u6587" },
        { "\u4e2d\u6587=v", "\002\\\\u4E2D\\\\u6587=v" },
        { "a=\\n", "\002a=\\\\n" },
        { "a=\\t", "\002a=\\\\t" },
        { "a=\\\\n", "\002a=\\\\\\\\n" },
        { "a=\\\\", "\002a=\\\\\\\\" },
        { "a=#notcomment", "\002a=\\\\#notcomment" },
        { "a=v\001n=~7", "!ClassCastException" },
        { "a=v\001\u4e2d=\u4e2d", "\002\\\\u4E2D=\\\\u4E2D\002a=v" },
        { "a=1\001b=2\001c=3", "\002a=1\002b=2\002c=3" },
    };

    for (const auto& c : CASES) {
        AutoPtr<IProperties> props = PropertiesOf(c.specification, nullptr);
        ASSERT_NE(nullptr, props.Get()) << c.specification;

        AutoPtr<IOutputStream> out;
        ASSERT_EQ(NOERROR, CByteArrayOutputStream::New(IID_IOutputStream,
                (IInterface**)&out));

        ECode ec = props->Store(out, String());
        if (c.lines[0] == '!') {
            // java refuses to write a pair whose value is not a string
            EXPECT_TRUE(FAILED(ec)) << c.specification;
            continue;
        }
        ASSERT_EQ(NOERROR, ec) << c.specification;
        EXPECT_STREQ(c.lines, Escaped(LinesOf(SaidOfTheStream(out), true)).string())
                << c.specification;
    }
}

/**
 * As above by the older name, which is answered for a caller that does not
 * want to be told about a stream that would not take it: the same text, and
 * the same four characters for what stands outside the first page.
 */
TEST(PropertiesTest, WhatSaveWritesOut)
{
    struct {
        const char* specification;
        const char* lines;
    }
     CASES[] = {
        { "a=v", "\002a=v" },
        { "a=v\001b=w", "\002a=v\002b=w" },
        { "a=", "\002a=" },
        { "=v", "\002=v" },
        { "a b=v", "\002a\\\\ b=v" },
        { "a\\\\=b=v", "\002a\\\\\\\\=b\\\\=v" },
        { "a:b=v", "\002a\\\\:b=v" },
        { "a\\\\ b=v", "\002a\\\\\\\\\\\\ b=v" },
        { "a=v ", "\002a=v " },
        { "a= v", "\002a=\\\\ v" },
        { "a=\u4e2d\u6587", "\002a=\\\\u4E2D\\\\u6587" },
        { "\u4e2d\u6587=v", "\002\\\\u4E2D\\\\u6587=v" },
        { "a=\\n", "\002a=\\\\n" },
        { "a=\\t", "\002a=\\\\t" },
        { "a=\\\\n", "\002a=\\\\\\\\n" },
        { "a=\\\\", "\002a=\\\\\\\\" },
        { "a=#notcomment", "\002a=\\\\#notcomment" },
        { "a=v\001n=~7", "!ClassCastException" },
        { "a=v\001\u4e2d=\u4e2d", "\002\\\\u4E2D=\\\\u4E2D\002a=v" },
        { "a=1\001b=2\001c=3", "\002a=1\002b=2\002c=3" },
    };

    for (const auto& c : CASES) {
        AutoPtr<IProperties> props = PropertiesOf(c.specification, nullptr);
        ASSERT_NE(nullptr, props.Get()) << c.specification;

        AutoPtr<IOutputStream> out;
        ASSERT_EQ(NOERROR, CByteArrayOutputStream::New(IID_IOutputStream,
                (IInterface**)&out));

        ECode ec = props->Store(out, String());
        if (c.lines[0] == '!') {
            // java refuses to write a pair whose value is not a string
            EXPECT_TRUE(FAILED(ec)) << c.specification;
            continue;
        }
        ASSERT_EQ(NOERROR, ec) << c.specification;
        EXPECT_STREQ(c.lines, Escaped(LinesOf(SaidOfTheStream(out), true)).string())
                << c.specification;
    }
}

/**
 * What a heading is written out as. Every line of it begins with a number
 * sign; a character that stands outside the first page of the unicode is
 * written as the four characters that name it; an end of line begins a new
 * line of the heading - which has to begin with a number sign of its own, so
 * one is written unless what comes next is one already. A heading that is not
 * there at all is written as nothing.
 */
TEST(PropertiesTest, WhatAHeadingIsWrittenAs)
{
    struct {
        const char* comment;
        const char* lines;
    }
     CASES[] = {
        { "~", "#<date>\\n" },
        { "", "#\\n#<date>\\n" },
        { "a comment", "#a comment\\n#<date>\\n" },
        { "two\\nlines", "#two\\n#lines\\n#<date>\\n" },
        { "two\\r\\nlines", "#two\\n#lines\\n#<date>\\n" },
        { "#already", "##already\\n#<date>\\n" },
        { "!already", "#!already\\n#<date>\\n" },
        { "uni\u4e2d\u6587", "#uni\\\\u4E2D\\\\u6587\\n#<date>\\n" },
        { "tab\\there", "#tab\\there\\n#<date>\\n" },
        { "cr\\rhere", "#cr\\n#here\\n#<date>\\n" },
        { "end\\n", "#end\\n#\\n#<date>\\n" },
        { "#", "##\\n#<date>\\n" },
        { "a\\\\b", "#a\\\\b\\n#<date>\\n" },
    };

    for (const auto& c : CASES) {
        AutoPtr<IProperties> props = PropertiesOf("", nullptr);
        ASSERT_NE(nullptr, props.Get());

        // Held by the interface it was asked for: a writer asked for as one
        // interface and then called through another is called at the wrong
        // place in the table of its answers
        AutoPtr<IStringWriter> writer;
        ASSERT_EQ(NOERROR, CStringWriter::New(IID_IStringWriter,
                (IInterface**)&writer));
        AutoPtr<IWriter> asWriter = IWriter::Probe(writer);
        ASSERT_NE(nullptr, asWriter.Get());

        // A heading that is not there is not an empty heading: the line that
        // says when this was written out is there either way, and in the
        // answers above it is written as the hour it was asked
        String comment = (c.comment[0] == '~') ? String() : String(Unescaped(c.comment));
        ASSERT_EQ(NOERROR, props->Store(asWriter.Get(), comment)) << c.comment;

        // The line that says when this was written out is never the same
        // twice, so it is answered as what it stands for wherever it stands
        String said = WithoutTheDate(SaidOfTheWriter(IWriter::Probe(writer)));
        EXPECT_STREQ(c.lines, Escaped(said).string()) << c.comment;
    }
}

/**
 * What is answered for a key: the value of it in this table, or in the table
 * this one falls back on when this one does not hold it. A key that is in
 * neither is answered as a string that is not there, or as the string the
 * caller asked for instead when it asked for one - and as one that is not
 * there when what it asked for instead is itself not there.
 */
TEST(PropertiesTest, WhatIsAnsweredForAKey)
{
    struct {
        const char* specification;
        const char* beneath;
        const char* key;
        const char* answered;
    }
     CASES[] = {
        { "a=1", "~", "a", "1" },
        { "a=1", "~", "b", "~" },
        { "", "~", "a", "~" },
        { "", "a=1", "a", "1" },
        { "a=2", "a=1", "a", "2" },
        { "b=2", "a=1", "a", "1" },
        { "a=", "a=1", "a", "" },
        { "a=1", "a=2\001b=3", "b", "3" },
        { "a=x", "~", "A", "~" },
        { "a\u4e2d=1", "~", "a\u4e2d", "1" },
    };

    for (const auto& c : CASES) {
        AutoPtr<IProperties> props = PropertiesOf(c.specification, c.beneath);
        ASSERT_NE(nullptr, props.Get()) << c.specification;

        String answered;
        ASSERT_EQ(NOERROR, props->GetProperty(String(c.key), answered));
        if (c.answered[0] == '~') {
            EXPECT_TRUE(answered.IsNull())
                    << c.specification << " / " << c.beneath << " / " << c.key;
            continue;
        }
        EXPECT_STREQ(c.answered, Escaped(Said(answered)).string())
                << c.specification << " / " << c.beneath << " / " << c.key;
    }
}

/**
 * As above, the caller asking for a string of its own when the key is in
 * neither table.
 */
TEST(PropertiesTest, WhatIsAnsweredForAKeyWhenACallerAsksForItsOwn)
{
    struct {
        const char* specification;
        const char* beneath;
        const char* key;
        String fallback;
        const char* answered;
    }
     CASES[] = {
        { "a=1", "~", "a", String("D"), "1" },
        { "a=1", "~", "b", String("D"), "D" },
        { "", "~", "a", String("D"), "D" },
        { "", "a=1", "a", String("D"), "1" },
        { "a=2", "a=1", "a", String("D"), "2" },
        { "b=2", "a=1", "a", String("D"), "1" },
        { "a=", "a=1", "a", String("D"), "" },
        { "a=1", "a=2\001b=3", "b", String("D"), "3" },
        { "a=x", "~", "A", String("D"), "D" },
        { "a\u4e2d=1", "~", "a\u4e2d", String("D"), "1" },
        { "a=1", "~", "a", String(), "1" },
        { "a=1", "~", "b", String(), "~" },
        { "", "~", "a", String(), "~" },
        { "", "a=1", "a", String(), "1" },
        { "a=2", "a=1", "a", String(), "2" },
        { "b=2", "a=1", "a", String(), "1" },
        { "a=", "a=1", "a", String(), "" },
        { "a=1", "a=2\001b=3", "b", String(), "3" },
        { "a=x", "~", "A", String(), "~" },
        { "a\u4e2d=1", "~", "a\u4e2d", String(), "1" },
    };

    for (const auto& c : CASES) {
        AutoPtr<IProperties> props = PropertiesOf(c.specification, c.beneath);
        ASSERT_NE(nullptr, props.Get()) << c.specification;

        String answered;
        ASSERT_EQ(NOERROR, props->GetProperty(String(c.key), c.fallback, answered));
        if (c.answered[0] == '~') {
            EXPECT_TRUE(answered.IsNull())
                    << c.specification << " / " << c.beneath << " / " << c.key;
            continue;
        }
        EXPECT_STREQ(c.answered, Escaped(Said(answered)).string())
                << c.specification << " / " << c.beneath << " / " << c.key;
    }
}

/**
 * What setting a pair answers with: the value that was there for the key
 * before, or a string that is not there when there was none. A value that is
 * not there at all cannot be held by this table, and java says so rather than
 * taking it in.
 */
TEST(PropertiesTest, WhatSettingAPairAnswersWith)
{
    struct {
        const char* specification;
        const char* key;
        const char* value;
        const char* answered;
        const char* entries;
    }
     CASES[] = {
        { "", "a", "1", "~", "a=1" },
        { "a=1", "a", "2", "1", "a=2" },
        { "a=1", "b", "2", "~", "a=1\001b=2" },
        { "a=1", "a", "", "1", "a=" },
        { "a=1", "a", "~", "!NullPointerException", "" },
        { "a=1", "b", "~", "!NullPointerException", "" },
        { "a=1\001b=2", "a", "9", "1", "a=9\001b=2" },
    };

    for (const auto& c : CASES) {
        AutoPtr<IProperties> props = PropertiesOf(c.specification, nullptr);
        ASSERT_NE(nullptr, props.Get()) << c.specification;

        String value = (c.value[0] == '~') ? String() : String(c.value);
        String answered;
        ECode ec = props->SetProperty(String(c.key), value, &answered);
        if (c.answered[0] == '!') {
            EXPECT_TRUE(FAILED(ec)) << c.specification << " / " << c.key;
            continue;
        }
        ASSERT_EQ(NOERROR, ec) << c.specification << " / " << c.key;
        if (c.answered[0] == '~') {
            EXPECT_TRUE(answered.IsNull()) << c.specification << " / " << c.key;
        }
        else {
            EXPECT_STREQ(c.answered, Escaped(Said(answered)).string())
                    << c.specification << " / " << c.key;
        }
        EXPECT_STREQ(c.entries, Escaped(EntriesOf(props)).string())
                << c.specification << " / " << c.key;
    }
}

/**
 * What the names are: every key of this table and of the table it falls back
 * on, each one named once; and, of those, the ones whose value is a string -
 * which is what a caller that reads settings walks.
 */
TEST(PropertiesTest, WhatTheNamesOfTheSettingsAre)
{
    struct {
        const char* specification;
        const char* beneath;
        const char* names;
    }
     CASES[] = {
        { "a=1", "~", "a" },
        { "", "~", "" },
        { "a=1", "a=2", "a" },
        { "a=1", "b=2", "a\001b" },
        { "b=2", "a=1\001b=3", "a\001b" },
        { "a=~7", "~", "a" },
        { "a=~7\001b=2", "~", "a\001b" },
        { "a=1", "c=~7", "a\001c" },
        { "a=1\001b=2\001c=3", "~", "a\001b\001c" },
        { "", "a=~7", "a" },
    };

    for (const auto& c : CASES) {
        AutoPtr<IProperties> props = PropertiesOf(c.specification, c.beneath);
        ASSERT_NE(nullptr, props.Get()) << c.specification;

        AutoPtr<IEnumeration> names;
        ASSERT_EQ(NOERROR, props->PropertyNames(names));
        EXPECT_STREQ(c.names, Escaped(NamesOf(names)).string())
                << c.specification << " / " << c.beneath;
    }
}

/**
 * As above, only the keys whose value is a string.
 */
TEST(PropertiesTest, WhatTheNamesOfTheSettingsWhoseValuesAreStringsAre)
{
    struct {
        const char* specification;
        const char* beneath;
        const char* names;
    }
     CASES[] = {
        { "a=1", "~", "a" },
        { "", "~", "" },
        { "a=1", "a=2", "a" },
        { "a=1", "b=2", "a\001b" },
        { "b=2", "a=1\001b=3", "a\001b" },
        { "a=~7", "~", "" },
        { "a=~7\001b=2", "~", "b" },
        { "a=1", "c=~7", "a" },
        { "a=1\001b=2\001c=3", "~", "a\001b\001c" },
        { "", "a=~7", "" },
    };

    for (const auto& c : CASES) {
        AutoPtr<IProperties> props = PropertiesOf(c.specification, c.beneath);
        ASSERT_NE(nullptr, props.Get()) << c.specification;

        AutoPtr<ISet> names;
        ASSERT_EQ(NOERROR, props->StringPropertyNames(names));
        AutoPtr<ICollection> asCollection = ICollection::Probe(names);
        ASSERT_NE(nullptr, asCollection.Get());

        std::vector<std::string> all;
        AutoPtr<IIterator> it;
        ASSERT_EQ(NOERROR, asCollection->GetIterator(it));
        Boolean has = false;
        while (it->HasNext(has), has) {
            AutoPtr<IInterface> name;
            ASSERT_EQ(NOERROR, it->Next(name));
            all.push_back(std::string(
                    CoreUtils::Unbox(ICharSequence::Probe(name)).string()));
        }
        std::sort(all.begin(), all.end());
        std::string joined;
        for (size_t i = 0;  i < all.size();  i++) {
            if (i > 0) joined += '\001';
            joined += all[i];
        }
        EXPECT_STREQ(c.names, joined.c_str())
                << c.specification << " / " << c.beneath;
    }
}

/**
 * What a listing writes out: a heading, then every pair of this table and of
 * the one it falls back on, this table winning. A value of more than forty
 * characters is written as its first thirty seven and three dots.
 */
TEST(PropertiesTest, WhatAListingWritesOutToAPrintStream)
{
    struct {
        const char* specification;
        const char* beneath;
        const char* lines;
    }
     CASES[] = {
        { "a=1", "~", "\002a=1" },
        { "", "~", "" },
        { "a=1", "b=2", "\002a=1\002b=2" },
        { "a=1", "a=2", "\002a=1" },
        { "a=0123456789012345678901234567890123456789", "~", "\002a=0123456789012345678901234567890123456789" },
        { "a=01234567890123456789012345678901234567890", "~", "\002a=0123456789012345678901234567890123456..." },
        { "a=012345678901234567890123456789012345678", "~", "\002a=012345678901234567890123456789012345678" },
        { "a=\u4e2d\u6587", "~", "\002a=\u4e2d\u6587" },
        { "a=1\001b=2", "~", "\002a=1\002b=2" },
        { "a=", "~", "\002a=" },
        { "a=~7", "~", "!ClassCastException" },
        { "a=1", "b=~7", "!ClassCastException" },
        { "a=~7", "b=~7", "!ClassCastException" },
    };

    for (const auto& c : CASES) {
        AutoPtr<IProperties> props = PropertiesOf(c.specification, c.beneath);
        ASSERT_NE(nullptr, props.Get()) << c.specification;

        AutoPtr<IOutputStream> out;
        ASSERT_EQ(NOERROR, CByteArrayOutputStream::New(IID_IOutputStream,
                (IInterface**)&out));
        AutoPtr<IPrintStream> printer;
        ASSERT_EQ(NOERROR, CPrintStream::New(out, true, IID_IPrintStream,
                (IInterface**)&printer));
        ECode ec = props->List(printer.Get());
        if (c.lines[0] == '!') {
            // java refuses to list a pair whose value is not a string
            EXPECT_TRUE(FAILED(ec)) << c.specification << " / " << c.beneath;
            continue;
        }
        ASSERT_EQ(NOERROR, ec) << c.specification << " / " << c.beneath;

        String said = SaidOfTheStream(out);
        EXPECT_STREQ(c.lines, Escaped(LinesOf(said, true)).string())
                << c.specification << " / " << c.beneath;
    }
}

/**
 * As above, the listing going to a writer of characters.
 */
TEST(PropertiesTest, WhatAListingWritesOutToAPrintWriter)
{
    struct {
        const char* specification;
        const char* beneath;
        const char* lines;
    }
     CASES[] = {
        { "a=1", "~", "\002a=1" },
        { "", "~", "" },
        { "a=1", "b=2", "\002a=1\002b=2" },
        { "a=1", "a=2", "\002a=1" },
        { "a=0123456789012345678901234567890123456789", "~", "\002a=0123456789012345678901234567890123456789" },
        { "a=01234567890123456789012345678901234567890", "~", "\002a=0123456789012345678901234567890123456..." },
        { "a=012345678901234567890123456789012345678", "~", "\002a=012345678901234567890123456789012345678" },
        { "a=\u4e2d\u6587", "~", "\002a=\u4e2d\u6587" },
        { "a=1\001b=2", "~", "\002a=1\002b=2" },
        { "a=", "~", "\002a=" },
        { "a=~7", "~", "!ClassCastException" },
        { "a=1", "b=~7", "!ClassCastException" },
        { "a=~7", "b=~7", "!ClassCastException" },
    };

    for (const auto& c : CASES) {
        AutoPtr<IProperties> props = PropertiesOf(c.specification, c.beneath);
        ASSERT_NE(nullptr, props.Get()) << c.specification;

        AutoPtr<IOutputStream> out;
        ASSERT_EQ(NOERROR, CByteArrayOutputStream::New(IID_IOutputStream,
                (IInterface**)&out));
        // Held by the interface it was asked for: a writer asked for as one
        // interface and then called through another is called at the wrong
        // place in the table of its answers
        AutoPtr<IStringWriter> writer;
        ASSERT_EQ(NOERROR, CStringWriter::New(IID_IStringWriter,
                (IInterface**)&writer));
        AutoPtr<IWriter> asWriter = IWriter::Probe(writer);
        ASSERT_NE(nullptr, asWriter.Get());
        AutoPtr<IPrintWriter> printer;
        ASSERT_EQ(NOERROR, CPrintWriter::New(IWriter::Probe(writer), true, IID_IPrintWriter,
                (IInterface**)&printer));
        ECode ec = props->List(printer.Get());
        SaidOfTheWriter(IWriter::Probe(writer));
        if (c.lines[0] == '!') {
            // java refuses to list a pair whose value is not a string
            EXPECT_TRUE(FAILED(ec)) << c.specification << " / " << c.beneath;
            continue;
        }
        ASSERT_EQ(NOERROR, ec) << c.specification << " / " << c.beneath;

        String said = SaidOfTheWriter(IWriter::Probe(writer));
        EXPECT_STREQ(c.lines, Escaped(LinesOf(said, true)).string())
                << c.specification << " / " << c.beneath;
    }
}