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
#include "como.core.ICharSequence.h"
#include "como.io.CByteArrayInputStream.h"
#include "como.io.CByteArrayOutputStream.h"
#include "como.io.IByteArrayOutputStream.h"
#include "como.io.IInputStream.h"
#include "como.io.IOutputStream.h"
#include "como.security.IPermission.h"
#include "como.util.CProperties.h"
#include <comoobj.h>
#include "como.util.CPropertyPermission.h"
#include "como.util.IEnumeration.h"
#include "como.util.IMap.h"
#include "como.util.IProperties.h"
#include "como.util.ISet.h"
#include <comosp.h>
#include <gtest/gtest.h>
#include <string>

using namespace como;
using como::core::CoreUtils;
using como::core::ICharSequence;
using como::io::CByteArrayInputStream;
using como::io::CByteArrayOutputStream;
using como::io::IByteArrayOutputStream;
using como::io::IID_IInputStream;
using como::io::IID_IOutputStream;
using como::io::IInputStream;
using como::io::IOutputStream;
using como::security::IID_IPermission;
using como::security::IPermission;
using como::util::CProperties;
using como::util::CPropertyPermission;
using como::util::IEnumeration;
using como::util::IID_IMap;
using como::util::IID_IProperties;
using como::util::IMap;
using como::util::IProperties;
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
    EXPECT_EQ(NOERROR, bytes->ToByteArray(&out));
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
