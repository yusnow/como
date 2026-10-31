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

#include "como.util.CLocale.h"
#include "como.util.CLocaleBuilder.h"
#include "como.util.ILocale.h"
#include "como.util.ILocaleBuilder.h"
#include <comoobj.h>
#include <comosp.h>
#include <gtest/gtest.h>

#include <cstring>
#include <string>

using namespace como;
using como::util::E_ILLFORMED_LOCALE_EXCEPTION;
using como::util::CLocale;
using como::util::CLocaleBuilder;
using como::util::IID_ILocale;
using como::util::IID_ILocaleBuilder;
using como::util::ILocale;
using como::util::ILocaleBuilder;

static AutoPtr<ILocaleBuilder> NewLocaleBuilder()
{
    AutoPtr<ILocaleBuilder> builder;
    CLocaleBuilder::New(IID_ILocaleBuilder, (IInterface**)&builder);
    return builder;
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

TEST(LocaleBuilderTest, TestIsRegisteredAsLocaleBuilder)
{
    AutoPtr<ILocaleBuilder> builder;
    EXPECT_EQ(NOERROR, CLocaleBuilder::New(IID_ILocaleBuilder,
            (IInterface**)&builder));
    ASSERT_NE(nullptr, builder.Get());
    EXPECT_NE(nullptr, ILocaleBuilder::Probe(builder.Get()));
}

TEST(LocaleBuilderTest, TestBuildOfALanguageAndARegion)
{
    AutoPtr<ILocaleBuilder> builder = NewLocaleBuilder();
    ASSERT_NE(nullptr, builder.Get());

    // A builder answers with the locale of the language and the region it
    // was given.
    EXPECT_EQ(NOERROR, builder->SetLanguage(String("en")));
    EXPECT_EQ(NOERROR, builder->SetRegion(String("US")));

    AutoPtr<ILocale> locale;
    EXPECT_EQ(NOERROR, builder->Build(locale));
    ASSERT_NE(nullptr, locale.Get());

    String language, country;
    EXPECT_EQ(NOERROR, locale->GetLanguage(language));
    ExpectSameString(String("en"), language);
    EXPECT_EQ(NOERROR, locale->GetCountry(country));
    ExpectSameString(String("US"), country);
}

TEST(LocaleBuilderTest, TestBuildOfALanguageTag)
{
    AutoPtr<ILocaleBuilder> builder = NewLocaleBuilder();
    ASSERT_NE(nullptr, builder.Get());

    // A builder answers with the locale of the tag of a language it was
    // given.
    EXPECT_EQ(NOERROR, builder->SetLanguageTag(String("zh-CN")));

    AutoPtr<ILocale> locale;
    EXPECT_EQ(NOERROR, builder->Build(locale));
    ASSERT_NE(nullptr, locale.Get());

    String language, country;
    EXPECT_EQ(NOERROR, locale->GetLanguage(language));
    ExpectSameString(String("zh"), language);
    EXPECT_EQ(NOERROR, locale->GetCountry(country));
    ExpectSameString(String("CN"), country);
}

TEST(LocaleBuilderTest, TestBuildOfAScriptAndAVariant)
{
    AutoPtr<ILocaleBuilder> builder = NewLocaleBuilder();
    ASSERT_NE(nullptr, builder.Get());

    EXPECT_EQ(NOERROR, builder->SetLanguage(String("zh")));
    EXPECT_EQ(NOERROR, builder->SetScript(String("Hans")));
    EXPECT_EQ(NOERROR, builder->SetRegion(String("CN")));
    EXPECT_EQ(NOERROR, builder->SetVariant(String("POSIX")));

    // What a builder was given is answered for by the locale it builds, and
    // it is named by them all.
    AutoPtr<ILocale> locale;
    EXPECT_EQ(NOERROR, builder->Build(locale));
    ASSERT_NE(nullptr, locale.Get());

    String script, variant;
    EXPECT_EQ(NOERROR, locale->GetScript(script));
    ExpectSameString(String("Hans"), script);
    EXPECT_EQ(NOERROR, locale->GetVariant(variant));
    ExpectSameString(String("POSIX"), variant);

    String name = Object::ToString(locale.Get());
    EXPECT_FALSE(name.IsEmpty());
}

TEST(LocaleBuilderTest, TestBuildOfTheLocaleItWasGiven)
{
    AutoPtr<ILocale> given;
    EXPECT_EQ(NOERROR, CLocale::New(String("fr"), String("FR"), IID_ILocale,
            (IInterface**)&given));
    ASSERT_NE(nullptr, given.Get());

    AutoPtr<ILocaleBuilder> builder = NewLocaleBuilder();
    ASSERT_NE(nullptr, builder.Get());
    EXPECT_EQ(NOERROR, builder->SetLocale(given));

    // A builder answers with the locale it was given, neither more nor
    // less.
    AutoPtr<ILocale> locale;
    EXPECT_EQ(NOERROR, builder->Build(locale));
    ASSERT_NE(nullptr, locale.Get());

    String language, country;
    EXPECT_EQ(NOERROR, locale->GetLanguage(language));
    ExpectSameString(String("fr"), language);
    EXPECT_EQ(NOERROR, locale->GetCountry(country));
    ExpectSameString(String("FR"), country);
}

TEST(LocaleBuilderTest, TestExtensionsAreSetAndCleared)
{
    AutoPtr<ILocaleBuilder> builder = NewLocaleBuilder();
    ASSERT_NE(nullptr, builder.Get());

    EXPECT_EQ(NOERROR, builder->SetLanguage(String("ja")));
    EXPECT_EQ(NOERROR, builder->SetRegion(String("JP")));
    EXPECT_EQ(NOERROR, builder->SetExtension('u', String("ca-japanese")));
    EXPECT_EQ(NOERROR, builder->SetUnicodeLocaleKeyword(String("co"),
            String("phonebk")));
    EXPECT_EQ(NOERROR, builder->AddUnicodeLocaleAttribute(String("attr")));

    AutoPtr<ILocale> locale;
    EXPECT_EQ(NOERROR, builder->Build(locale));
    ASSERT_NE(nullptr, locale.Get());
    String name = Object::ToString(locale.Get());
    EXPECT_FALSE(name.IsEmpty());

    // The extensions of a builder are taken away from it, and the locale it
    // builds then is the one of its language and region alone.
    EXPECT_EQ(NOERROR, builder->RemoveUnicodeLocaleAttribute(String("attr")));
    EXPECT_EQ(NOERROR, builder->ClearExtensions());

    AutoPtr<ILocale> plain;
    EXPECT_EQ(NOERROR, builder->Build(plain));
    ASSERT_NE(nullptr, plain.Get());
    String language;
    EXPECT_EQ(NOERROR, plain->GetLanguage(language));
    ExpectSameString(String("ja"), language);
}

TEST(LocaleBuilderTest, TestTheBuilderIsCleared)
{
    AutoPtr<ILocaleBuilder> builder = NewLocaleBuilder();
    ASSERT_NE(nullptr, builder.Get());

    EXPECT_EQ(NOERROR, builder->SetLanguage(String("de")));
    EXPECT_EQ(NOERROR, builder->SetRegion(String("DE")));
    EXPECT_EQ(NOERROR, builder->Clear());

    // A builder that was cleared builds the locale of no language and no
    // region at all.
    AutoPtr<ILocale> locale;
    EXPECT_EQ(NOERROR, builder->Build(locale));
    ASSERT_NE(nullptr, locale.Get());

    String language, country;
    EXPECT_EQ(NOERROR, locale->GetLanguage(language));
    EXPECT_TRUE(language.IsEmpty());
    EXPECT_EQ(NOERROR, locale->GetCountry(country));
    EXPECT_TRUE(country.IsEmpty());
}

TEST(LocaleBuilderTest, TestLargeScaleBuilds)
{
    const Integer count = 500;
    AutoPtr<ILocaleBuilder> builder = NewLocaleBuilder();
    ASSERT_NE(nullptr, builder.Get());

    // Every one of five hundred languages and regions is built in turn.
    for (Integer i = 0;  i < count;  ++i) {
        EXPECT_EQ(NOERROR, builder->Clear());
        EXPECT_EQ(NOERROR, builder->SetLanguage(String::Format("%c%c", 'm' + i % 13, 'n' + (i / 13) % 13)));
        EXPECT_EQ(NOERROR, builder->SetRegion(String::Format("%c%c", 'A' + i % 26, 'A' + (i / 26) % 26)));

        AutoPtr<ILocale> locale;
        EXPECT_EQ(NOERROR, builder->Build(locale));
        ASSERT_NE(nullptr, locale.Get());

        String language;
        EXPECT_EQ(NOERROR, locale->GetLanguage(language));
        ExpectSameString(String::Format("%c%c", 'm' + i % 13, 'n' + (i / 13) % 13), language);
    }
}

/**
 * What a builder refuses. java's Locale.Builder answers IllformedLocaleException
 * for a subtag that is not one, and the shapes it accepts are the ones the
 * language tag grammar of BCP 47 has: a language is two or three letters, or
 * four to eight; a script is four letters; a region is two letters or three
 * digits; a variant is five to eight characters, or four that begin with a
 * digit; and a tag has to be one.
 *
 * The answers here are those of JDK 17, asked of `new Locale.Builder()`.
 */
TEST(LocaleBuilderTest, SubtagsThatAreNotSubtagsAreRefused)
{
    struct Row {
        const char* mWhat;
        const char* mValue;
        Boolean mAccepted;
    };
    static const Row ROWS[] = {
        // Language: two or three letters, or four to eight.
        { "language", "", true },
        { "language", "en", true },
        { "language", "EN", true },
        { "language", "abc", true },
        { "language", "abcd", true },
        { "language", "a", false },
        { "language", "e1", false },
        // Script: four letters.
        { "script", "", true },
        { "script", "Latn", true },
        { "script", "Lat", false },
        { "script", "Latin1", false },
        { "script", "1234", false },
        // Region: two letters or three digits.
        { "region", "", true },
        { "region", "US", true },
        { "region", "U", false },
        { "region", "USA", false },
        { "region", "12", false },
        { "region", "1", false },
        { "region", "ZZZ", false },
        // Variant: five to eight characters, or four beginning with a digit.
        { "variant", "", true },
        { "variant", "POSIX", true },
        { "variant", "1234", true },
        { "variant", "POSIX!", false },
        { "variant", "A", false },
        { "variant", "vari", false },
        // A whole tag.
        { "tag", "en-US", true },
        { "tag", "zh-Hant-TW", true },
        { "tag", "en-US-x-foo", true },
        { "tag", "", false },
        { "tag", "en_US", false },
        { "tag", "en-", false },
    };

    for (const Row& row : ROWS) {
        AutoPtr<ILocaleBuilder> builder = NewLocaleBuilder();
        ASSERT_TRUE(builder != nullptr);
        SCOPED_TRACE(std::string(row.mWhat) + " \"" + row.mValue + "\"");

        ECode ec = NOERROR;
        if (0 == strcmp(row.mWhat, "language")) {
            ec = builder->SetLanguage(String(row.mValue));
        }
        else if (0 == strcmp(row.mWhat, "script")) {
            ec = builder->SetScript(String(row.mValue));
        }
        else if (0 == strcmp(row.mWhat, "region")) {
            ec = builder->SetRegion(String(row.mValue));
        }
        else if (0 == strcmp(row.mWhat, "variant")) {
            ec = builder->SetVariant(String(row.mValue));
        }
        else {
            ec = builder->SetLanguageTag(String(row.mValue));
        }

        if (row.mAccepted) {
            EXPECT_EQ(NOERROR, ec) << "a well formed subtag was refused";
        }
        else {
            EXPECT_EQ(E_ILLFORMED_LOCALE_EXCEPTION, ec) << "an ill formed subtag was taken";
        }
    }
}

/**
 * What is built out of the parts that were given, and what is left after the
 * builder is cleared.
 */
TEST(LocaleBuilderTest, WhatIsBuiltOutOfThePartsAndWhatIsLeftAfterClearing)
{
    AutoPtr<ILocaleBuilder> builder = NewLocaleBuilder();
    ASSERT_TRUE(builder != nullptr);

    ASSERT_EQ(NOERROR, builder->SetLanguage(String("zh")));
    ASSERT_EQ(NOERROR, builder->SetScript(String("Hans")));
    ASSERT_EQ(NOERROR, builder->SetRegion(String("CN")));

    AutoPtr<ILocale> locale;
    ASSERT_EQ(NOERROR, builder->Build(locale));
    ASSERT_TRUE(locale != nullptr);
    String language, script, country;
    ASSERT_EQ(NOERROR, locale->GetLanguage(language));
    ASSERT_EQ(NOERROR, locale->GetScript(script));
    ASSERT_EQ(NOERROR, locale->GetCountry(country));
    EXPECT_STREQ("zh", language.string());
    EXPECT_STREQ("Hans", script.string());
    EXPECT_STREQ("CN", country.string());

    // Cleared, it builds the locale with nothing in it, which is what java
    // builds after a clear.
    ASSERT_EQ(NOERROR, builder->Clear());
    AutoPtr<ILocale> cleared;
    ASSERT_EQ(NOERROR, builder->Build(cleared));
    ASSERT_TRUE(cleared != nullptr);
    ASSERT_EQ(NOERROR, cleared->GetLanguage(language));
    EXPECT_STREQ("", language.string());
    ASSERT_EQ(NOERROR, cleared->GetCountry(country));
    EXPECT_STREQ("", country.string());
}
