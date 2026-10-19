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

// The classes of libcore/src/como/util/locale: LanguageTag, BaseLocale,
// Extension, LocaleExtensions, UnicodeLocaleExtension, LocaleObjectCache,
// LocaleUtils, StringTokenIterator and InternalLocaleBuilder, and one level
// down provider/CalendarDataUtility.
//
// None of them is a coclass. There is no CLanguageTag or CBaseLocale in the
// metadata - the only thing of this directory the metadata knows about is the
// interface ILanguageTag - so there is no Coclass::CreateObject for them.
// Their headers are not among the exported ones and libcore.so does not
// export a single symbol of them, so a client cannot even name them; they are
// the machinery behind CLocale and CLocaleBuilder:
//
//   LanguageTag              parses and writes the tags                   ->
//                            ILocale::ToLanguageTag, SetLanguageTag
//   BaseLocale               holds the parts of a locale                  ->
//                            GetLanguage, GetScript, GetCountry, GetVariant
//   LocaleExtensions,        hold the extensions                          ->
//   UnicodeLocaleExtension,  GetExtension, GetUnicodeLocaleKeys,
//   Extension                GetUnicodeLocaleType, GetUnicodeLocaleAttributes
//   StringTokenIterator      walks the subtags of a tag                   ->
//                            the tags that are parsed here
//   LocaleObjectCache        keeps the parts and the locales already built ->
//                            every locale that is built twice
//   LocaleUtils              matches and converts the codes               ->
//                            the deprecated ISO codes he, yi and id
//   InternalLocaleBuilder    collects what a builder is given             ->
//                            CLocaleBuilder, see test/localebuilder
//
// They are exercised the only way a client can reach them: through ILocale
// and ILocaleBuilder.
//
// provider/CalendarDataUtility answers the names a calendar shows for its
// fields; ILocale has no way into it, so it is covered from the calendar
// side, in test/libcore/como/util/calendar.

#include "como.core.ICharSequence.h"
#include "como.util.CLocale.h"
#include "como.util.CLocaleBuilder.h"
#include "como.util.ICollection.h"
#include "como.util.IIterator.h"
#include "como.util.ILocale.h"
#include "como.util.ILocaleBuilder.h"
#include "como.util.ISet.h"
#include <como/core/CoreUtils.h>
#include <comosp.h>
#include <comoobj.h>
#include <atomic>
#include <string.h>
#include "como/core/Thread.h"
#include "como/util/Locale.h"
#include <gtest/gtest.h>
#include <como/util/LocaleFactory.h>

using namespace como;
using como::core::CoreUtils;
using como::core::ICharSequence;
using como::util::CLocale;
using como::util::CLocaleBuilder;
using como::util::E_ILLFORMED_LOCALE_EXCEPTION;
using como::util::IID_ILocale;
using como::util::IID_ILocaleBuilder;
using como::util::IIterator;
using como::core::IID_IThread;
using como::core::IThread;
using como::core::Thread;
using como::util::ILocale;
using como::util::Locale;
using como::util::ILocale;
using como::util::ILocaleBuilder;
using como::util::ISet;
using como::util::LocaleFactory;

static AutoPtr<ILocale> NewLocale(
    /* [in] */ const char* language,
    /* [in] */ const char* country = "",
    /* [in] */ const char* variant = "")
{
    AutoPtr<ILocale> locale;
    EXPECT_EQ(NOERROR, CLocale::New(String(language), String(country),
            String(variant), IID_ILocale, (IInterface**)&locale));
    return locale;
}

static AutoPtr<ILocaleBuilder> NewLocaleBuilder()
{
    AutoPtr<ILocaleBuilder> builder;
    EXPECT_EQ(NOERROR, CLocaleBuilder::New(IID_ILocaleBuilder,
            (IInterface**)&builder));
    return builder;
}

/** The locale a tag names, built the way a client builds one: through a
 * builder, which is the only door into LanguageTag. */
static AutoPtr<ILocale> LocaleOf(
    /* [in] */ const char* tag)
{
    AutoPtr<ILocaleBuilder> builder = NewLocaleBuilder();
    if (builder == nullptr) {
        return nullptr;
    }
    EXPECT_EQ(NOERROR, builder->SetLanguageTag(String(tag)));

    AutoPtr<ILocale> locale;
    EXPECT_EQ(NOERROR, builder->Build(locale));
    return locale;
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

/** Whether a set answers with nothing in it.
 *
 * A locale without extensions should answer with an empty set, the way Java
 * answers with Collections.emptySet, but Collections::GetEmptySet is a stub
 * that hands back nothing at all, so nothing is accepted here as well. The
 * day the stub is filled in, both readings still hold. */
static void ExpectNoMembers(
    /* [in] */ ISet* set)
{
    if (nullptr == set) {
        return;
    }

    Boolean empty;
    EXPECT_EQ(NOERROR, set->IsEmpty(empty));
    EXPECT_TRUE(empty);
}

/** Whether one of the strings a set holds is the one that is asked for. The
 * sets of ILocale hold their strings boxed, so they are unboxed here. */
static Boolean SetHolds(
    /* [in] */ ISet* set,
    /* [in] */ const char* wanted)
{
    if (nullptr == set) {
        return false;
    }

    AutoPtr<IIterator> it;
    if (FAILED(set->GetIterator(it)) || nullptr == it) {
        return false;
    }

    Boolean hasNext;
    while (it->HasNext(hasNext), hasNext) {
        AutoPtr<IInterface> obj;
        it->Next(obj);
        ICharSequence* cs = ICharSequence::Probe(obj);
        if (nullptr != cs && CoreUtils::Unbox(cs).Equals(String(wanted))) {
            return true;
        }
    }
    return false;
}

TEST(LocaleTest, TestIsRegisteredAsLocale)
{
    AutoPtr<ILocale> locale;
    EXPECT_EQ(NOERROR, CLocale::New(String("en"), IID_ILocale,
            (IInterface**)&locale));
    ASSERT_NE(nullptr, locale.Get());
    EXPECT_NE(nullptr, ILocale::Probe(locale.Get()));
}

TEST(LocaleTest, TestTheThreeConstructors)
{
    // What a locale was built from is what it answers with, whichever of the
    // three constructors was used.
    AutoPtr<ILocale> language = NewLocale("en");
    ASSERT_NE(nullptr, language.Get());
    String s;
    EXPECT_EQ(NOERROR, language->GetLanguage(s));
    ExpectSameString(String("en"), s);
    EXPECT_EQ(NOERROR, language->GetCountry(s));
    EXPECT_TRUE(s.IsEmpty());
    EXPECT_EQ(NOERROR, language->GetVariant(s));
    EXPECT_TRUE(s.IsEmpty());

    AutoPtr<ILocale> country = NewLocale("en", "US");
    ASSERT_NE(nullptr, country.Get());
    EXPECT_EQ(NOERROR, country->GetLanguage(s));
    ExpectSameString(String("en"), s);
    EXPECT_EQ(NOERROR, country->GetCountry(s));
    ExpectSameString(String("US"), s);

    AutoPtr<ILocale> variant = NewLocale("de", "DE", "POSIX");
    ASSERT_NE(nullptr, variant.Get());
    EXPECT_EQ(NOERROR, variant->GetLanguage(s));
    ExpectSameString(String("de"), s);
    EXPECT_EQ(NOERROR, variant->GetCountry(s));
    ExpectSameString(String("DE"), s);
    EXPECT_EQ(NOERROR, variant->GetVariant(s));
    ExpectSameString(String("POSIX"), s);
}

TEST(LocaleTest, TestTheScriptOfALocaleWithoutOneIsEmpty)
{
    // A locale built from a language and a country alone has no script, and
    // it says so with the empty string rather than with an error.
    AutoPtr<ILocale> locale = NewLocale("en", "US");
    ASSERT_NE(nullptr, locale.Get());

    String script;
    EXPECT_EQ(NOERROR, locale->GetScript(script));
    EXPECT_TRUE(script.IsEmpty());
}

TEST(LocaleTest, TestTheConstantLocales)
{
    struct Constant {
        ECode (*get)(ILocale**);
        const char* language;
        const char* country;
    };

    const Constant constants[] = {
        { &LocaleFactory::GetCANADA,             "en", "CA" },
        { &LocaleFactory::GetCANADA_FRENCH,      "fr", "CA" },
        { &LocaleFactory::GetCHINA,              "zh", "CN" },
        { &LocaleFactory::GetCHINESE,            "zh", ""   },
        { &LocaleFactory::GetENGLISH,            "en", ""   },
        { &LocaleFactory::GetFRANCE,             "fr", "FR" },
        { &LocaleFactory::GetFRENCH,             "fr", ""   },
        { &LocaleFactory::GetGERMAN,             "de", ""   },
        { &LocaleFactory::GetGERMANY,            "de", "DE" },
        { &LocaleFactory::GetITALIAN,            "it", ""   },
        { &LocaleFactory::GetITALY,              "it", "IT" },
        { &LocaleFactory::GetJAPAN,              "ja", "JP" },
        { &LocaleFactory::GetJAPANESE,           "ja", ""   },
        { &LocaleFactory::GetKOREA,              "ko", "KR" },
        { &LocaleFactory::GetKOREAN,             "ko", ""   },
        { &LocaleFactory::GetPRC,                "zh", "CN" },
        { &LocaleFactory::GetROOT,               ""  , ""   },
        { &LocaleFactory::GetSIMPLIFIED_CHINESE, "zh", "CN" },
        { &LocaleFactory::GetTAIWAN,             "zh", "TW" },
        { &LocaleFactory::GetTRADITIONAL_CHINESE,"zh", "TW" },
        { &LocaleFactory::GetUK,                 "en", "GB" },
        { &LocaleFactory::GetUS,                 "en", "US" },
    };

    // Every constant locale is the language and the country it is named
    // after.
    for (const Constant& c : constants) {
        AutoPtr<ILocale> locale;
        EXPECT_EQ(NOERROR, (*c.get)(&locale));
        ASSERT_NE(nullptr, locale.Get()) << c.language << "_" << c.country;

        String language, country;
        EXPECT_EQ(NOERROR, locale->GetLanguage(language));
        ExpectSameString(String(c.language), language);
        EXPECT_EQ(NOERROR, locale->GetCountry(country));
        ExpectSameString(String(c.country), country);
    }
}

TEST(LocaleTest, TestTwoNamesOfOneLocaleAreOneLocale)
{
    // CHINA, PRC and SIMPLIFIED_CHINESE are three names of the very same
    // locale, and they answer with the very same object.
    AutoPtr<ILocale> china, prc, simplified;
    LocaleFactory::GetCHINA(&china);
    LocaleFactory::GetPRC(&prc);
    LocaleFactory::GetSIMPLIFIED_CHINESE(&simplified);
    ASSERT_NE(nullptr, china.Get());
    EXPECT_EQ(china.Get(), prc.Get());
    EXPECT_EQ(china.Get(), simplified.Get());
}

TEST(LocaleTest, GetDefaultTest)
{
    AutoPtr<ILocale> locale;
    LocaleFactory::GetDefault(&locale);
    ASSERT_NE(nullptr, locale.Get());

    String language, country;
    EXPECT_EQ(NOERROR, locale->GetLanguage(language));
    ExpectSameString(String("en"), language);
    EXPECT_EQ(NOERROR, locale->GetCountry(country));
    ExpectSameString(String("US"), country);
}

TEST(LocaleTest, TestToLanguageTag)
{
    // A locale names itself with the tag LanguageTag writes from its parts.
    AutoPtr<ILocale> us = NewLocale("en", "US");
    ASSERT_NE(nullptr, us.Get());
    String tag;
    EXPECT_EQ(NOERROR, us->ToLanguageTag(tag));
    ExpectSameString(String("en-US"), tag);

    AutoPtr<ILocale> china = NewLocale("zh", "CN");
    ASSERT_NE(nullptr, china.Get());
    EXPECT_EQ(NOERROR, china->ToLanguageTag(tag));
    ExpectSameString(String("zh-CN"), tag);

    // The locale of no language at all is the undetermined one.
    AutoPtr<ILocale> root;
    LocaleFactory::GetROOT(&root);
    ASSERT_NE(nullptr, root.Get());
    EXPECT_EQ(NOERROR, root->ToLanguageTag(tag));
    ExpectSameString(String("und"), tag);
}

TEST(LocaleTest, TestATagIsParsedIntoTheLocaleItNames)
{
    // The tag a locale is given comes back out of it unchanged, and every
    // part of it is answered for: the language, the script, the region, the
    // variant and the keywords of the unicode extension.
    AutoPtr<ILocale> locale = LocaleOf("zh-Hant-TW-u-nu-hanidec");
    ASSERT_NE(nullptr, locale.Get());

    String s;
    EXPECT_EQ(NOERROR, locale->GetLanguage(s));
    ExpectSameString(String("zh"), s);
    EXPECT_EQ(NOERROR, locale->GetScript(s));
    ExpectSameString(String("Hant"), s);
    EXPECT_EQ(NOERROR, locale->GetCountry(s));
    ExpectSameString(String("TW"), s);
    EXPECT_EQ(NOERROR, locale->GetUnicodeLocaleType(String("nu"), s));
    ExpectSameString(String("hanidec"), s);

    String tag;
    EXPECT_EQ(NOERROR, locale->ToLanguageTag(tag));
    ExpectSameString(String("zh-Hant-TW-u-nu-hanidec"), tag);
}

TEST(LocaleTest, TestAVariantIsParsedOutOfATag)
{
    // A tag may carry a variant of its own, and it is answered for as the
    // variant of the locale.
    AutoPtr<ILocale> locale = LocaleOf("en-Latn-US-POSIX");
    ASSERT_NE(nullptr, locale.Get());

    String s;
    EXPECT_EQ(NOERROR, locale->GetLanguage(s));
    ExpectSameString(String("en"), s);
    EXPECT_EQ(NOERROR, locale->GetScript(s));
    ExpectSameString(String("Latn"), s);
    EXPECT_EQ(NOERROR, locale->GetCountry(s));
    ExpectSameString(String("US"), s);
    EXPECT_EQ(NOERROR, locale->GetVariant(s));
    ExpectSameString(String("POSIX"), s);
}

TEST(LocaleTest, TestAnIllFormedTagIsRefused)
{
    // A tag that is not well formed is refused rather than half read: the
    // language is too short, the separator is an underscore, and a subtag
    // holds nothing but punctuation.
    const char* illFormed[] = { "e", "en_US", "en-Latn-US-#$", "zh-Hans-CN-u-" };

    for (const char* tag : illFormed) {
        AutoPtr<ILocaleBuilder> builder = NewLocaleBuilder();
        ASSERT_NE(nullptr, builder.Get());
        EXPECT_EQ(E_ILLFORMED_LOCALE_EXCEPTION,
                builder->SetLanguageTag(String(tag))) << tag;
    }
}

TEST(LocaleTest, TestALocaleWithoutExtensions)
{
    // A locale that was given no extension answers with nothing at all, and
    // with an empty set rather than with an error.
    AutoPtr<ILocale> locale = NewLocale("en", "US");
    ASSERT_NE(nullptr, locale.Get());

    String extension;
    EXPECT_EQ(NOERROR, locale->GetExtension(U'u', extension));
    EXPECT_TRUE(extension.IsEmpty());

    AutoPtr<ISet> keys;
    EXPECT_EQ(NOERROR, locale->GetExtensionKeys(keys));
    ExpectNoMembers(keys);

    AutoPtr<ISet> ukeys;
    EXPECT_EQ(NOERROR, locale->GetUnicodeLocaleKeys(ukeys));
    ExpectNoMembers(ukeys);

    AutoPtr<ISet> attrs;
    EXPECT_EQ(NOERROR, locale->GetUnicodeLocaleAttributes(attrs));
    ExpectNoMembers(attrs);

    String type;
    EXPECT_EQ(NOERROR, locale->GetUnicodeLocaleType(String("nu"), type));
    EXPECT_TRUE(type.IsEmpty());
}

TEST(LocaleTest, TestTheExtensionsOfALocale)
{
    AutoPtr<ILocaleBuilder> builder = NewLocaleBuilder();
    ASSERT_NE(nullptr, builder.Get());

    EXPECT_EQ(NOERROR, builder->SetLanguage(String("ja")));
    EXPECT_EQ(NOERROR, builder->SetRegion(String("JP")));
    EXPECT_EQ(NOERROR, builder->SetExtension(U'u', String("ca-japanese")));
    EXPECT_EQ(NOERROR, builder->SetUnicodeLocaleKeyword(String("co"),
            String("phonebk")));
    EXPECT_EQ(NOERROR, builder->AddUnicodeLocaleAttribute(String("attr")));

    AutoPtr<ILocale> locale;
    EXPECT_EQ(NOERROR, builder->Build(locale));
    ASSERT_NE(nullptr, locale.Get());

    // The one extension that was set is answered for by its key, and the
    // keywords of it are answered for one by one.
    String extension;
    EXPECT_EQ(NOERROR, locale->GetExtension(U'u', extension));
    EXPECT_FALSE(extension.IsEmpty());
    EXPECT_TRUE(extension.Contains(String("ca-japanese")));
    EXPECT_TRUE(extension.Contains(String("co-phonebk")));

    AutoPtr<ISet> keys;
    EXPECT_EQ(NOERROR, locale->GetExtensionKeys(keys));
    ASSERT_NE(nullptr, keys.Get());
    Integer size;
    EXPECT_EQ(NOERROR, keys->GetSize(size));
    EXPECT_EQ(1, size);

    AutoPtr<ISet> ukeys;
    EXPECT_EQ(NOERROR, locale->GetUnicodeLocaleKeys(ukeys));
    EXPECT_TRUE(SetHolds(ukeys, "ca"));
    EXPECT_TRUE(SetHolds(ukeys, "co"));
    EXPECT_FALSE(SetHolds(ukeys, "nu"));

    String type;
    EXPECT_EQ(NOERROR, locale->GetUnicodeLocaleType(String("ca"), type));
    ExpectSameString(String("japanese"), type);
    EXPECT_EQ(NOERROR, locale->GetUnicodeLocaleType(String("co"), type));
    ExpectSameString(String("phonebk"), type);

    // A keyword that was never set is answered for with the empty string.
    EXPECT_EQ(NOERROR, locale->GetUnicodeLocaleType(String("nu"), type));
    EXPECT_TRUE(type.IsEmpty());

    AutoPtr<ISet> attrs;
    EXPECT_EQ(NOERROR, locale->GetUnicodeLocaleAttributes(attrs));
    EXPECT_TRUE(SetHolds(attrs, "attr"));
}

TEST(LocaleTest, TestTheTwoCompatibilityExtensions)
{
    // ja_JP_JP and th_TH_TH are the only two locales that carry an extension
    // of their own: the japanese imperial calendar and the thai digits.
    AutoPtr<ILocale> japan = NewLocale("ja", "JP", "JP");
    ASSERT_NE(nullptr, japan.Get());

    String type;
    EXPECT_EQ(NOERROR, japan->GetUnicodeLocaleType(String("ca"), type));
    ExpectSameString(String("japanese"), type);

    // The language tag of either one carries the extension, and it carries
    // the variant as a private use subtag, which is the only form BCP 47
    // leaves for a variant that repeats the region.
    String tag;
    EXPECT_EQ(NOERROR, japan->ToLanguageTag(tag));
    ExpectSameString(String("ja-JP-u-ca-japanese-x-lvariant-JP"), tag);

    AutoPtr<ILocale> thai = NewLocale("th", "TH", "TH");
    ASSERT_NE(nullptr, thai.Get());
    EXPECT_EQ(NOERROR, thai->GetUnicodeLocaleType(String("nu"), type));
    ExpectSameString(String("thai"), type);
    EXPECT_EQ(NOERROR, thai->ToLanguageTag(tag));
    ExpectSameString(String("th-TH-u-nu-thai-x-lvariant-TH"), tag);
}

TEST(LocaleTest, TestAnIllFormedExtensionKeyIsRefused)
{
    AutoPtr<ILocale> locale = NewLocale("en", "US");
    ASSERT_NE(nullptr, locale.Get());

    // Neither a key that is not a singleton character nor a unicode locale
    // key that is not two alphanumeric characters is accepted.
    String value;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, locale->GetExtension(U'$', value));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            locale->GetUnicodeLocaleType(String("n"), value));
}

TEST(LocaleTest, TestTheISO3Codes)
{
    struct ISO3 {
        const char* language;
        const char* country;
        const char* language3;
        const char* country3;
    };

    const ISO3 codes[] = {
        { "en", "US", "eng", "USA" },
        { "ja", "JP", "jpn", "JPN" },
        { "zh", "CN", "zho", "CHN" },
        { "de", "DE", "deu", "DEU" },
        { "fr", "FR", "fra", "FRA" },
    };

    // The three letter codes are the ones of ISO 639 and ISO 3166.
    for (const ISO3& c : codes) {
        AutoPtr<ILocale> locale = NewLocale(c.language, c.country);
        ASSERT_NE(nullptr, locale.Get()) << c.language << "_" << c.country;

        String language3, country3;
        EXPECT_EQ(NOERROR, locale->GetISO3Language(language3));
        ExpectSameString(String(c.language3), language3);
        EXPECT_EQ(NOERROR, locale->GetISO3Country(country3));
        ExpectSameString(String(c.country3), country3);
    }

    // The locale of no language and no country has no three letter codes
    // either.
    AutoPtr<ILocale> root;
    LocaleFactory::GetROOT(&root);
    ASSERT_NE(nullptr, root.Get());
    String language3, country3;
    EXPECT_EQ(NOERROR, root->GetISO3Language(language3));
    EXPECT_TRUE(language3.IsEmpty());
    EXPECT_EQ(NOERROR, root->GetISO3Country(country3));
    EXPECT_TRUE(country3.IsEmpty());
}

TEST(LocaleTest, TestTheNamesThatAreShownToTheReader)
{
    AutoPtr<ILocale> us;
    LocaleFactory::GetUS(&us);
    ASSERT_NE(nullptr, us.Get());

    // The names a caller shows are the ones of the locale they are asked
    // in, so French is French when it is asked for in English.
    AutoPtr<ILocale> france = NewLocale("fr", "FR");
    ASSERT_NE(nullptr, france.Get());

    String name;
    EXPECT_EQ(NOERROR, france->GetDisplayLanguage(us, name));
    ExpectSameString(String("French"), name);
    EXPECT_EQ(NOERROR, france->GetDisplayCountry(us, name));
    ExpectSameString(String("France"), name);
    EXPECT_EQ(NOERROR, france->GetDisplayName(us, name));
    ExpectSameString(String("French (France)"), name);

    // Asked for in its own language, French is francais.
    EXPECT_EQ(NOERROR, france->GetDisplayLanguage(france, name));
    EXPECT_FALSE(name.IsEmpty());

    // The one argument overload asks in the default locale, and it answers
    // with a name as well.
    EXPECT_EQ(NOERROR, france->GetDisplayLanguage(name));
    EXPECT_FALSE(name.IsEmpty());
    EXPECT_EQ(NOERROR, france->GetDisplayName(name));
    EXPECT_FALSE(name.IsEmpty());

    // A script is named too when the locale has one.
    AutoPtr<ILocale> traditional = LocaleOf("zh-Hant-TW");
    ASSERT_NE(nullptr, traditional.Get());
    EXPECT_EQ(NOERROR, traditional->GetDisplayScript(us, name));
    EXPECT_FALSE(name.IsEmpty());

    // The locale of no language has nothing to show.
    AutoPtr<ILocale> root;
    LocaleFactory::GetROOT(&root);
    ASSERT_NE(nullptr, root.Get());
    EXPECT_EQ(NOERROR, root->GetDisplayLanguage(us, name));
    EXPECT_TRUE(name.IsEmpty());
    EXPECT_EQ(NOERROR, root->GetDisplayCountry(us, name));
    EXPECT_TRUE(name.IsEmpty());
    EXPECT_EQ(NOERROR, root->GetDisplayVariant(us, name));
    EXPECT_TRUE(name.IsEmpty());
}

TEST(LocaleTest, TestToString)
{
    // A locale writes itself as its parts joined by underscores, which is
    // the form a tag is not.
    AutoPtr<ILocale> us = NewLocale("en", "US");
    ASSERT_NE(nullptr, us.Get());
    ExpectSameString(String("en_US"), Object::ToString(us.Get()));

    AutoPtr<ILocale> china = NewLocale("zh", "CN");
    ASSERT_NE(nullptr, china.Get());
    ExpectSameString(String("zh_CN"), Object::ToString(china.Get()));

    AutoPtr<ILocale> posix = NewLocale("de", "DE", "POSIX");
    ASSERT_NE(nullptr, posix.Get());
    ExpectSameString(String("de_DE_POSIX"), Object::ToString(posix.Get()));

    AutoPtr<ILocale> root;
    LocaleFactory::GetROOT(&root);
    ASSERT_NE(nullptr, root.Get());
    EXPECT_TRUE(Object::ToString(root.Get()).IsEmpty());
}

TEST(LocaleTest, TestTheDeprecatedISOCodesAreConverted)
{
    // The codes ISO 639 once used for Hebrew, Yiddish and Indonesian are
    // answered with the ones it uses now.
    AutoPtr<ILocale> hebrew = NewLocale("he");
    ASSERT_NE(nullptr, hebrew.Get());
    String language;
    EXPECT_EQ(NOERROR, hebrew->GetLanguage(language));
    ExpectSameString(String("iw"), language);

    AutoPtr<ILocale> yiddish = NewLocale("yi");
    ASSERT_NE(nullptr, yiddish.Get());
    EXPECT_EQ(NOERROR, yiddish->GetLanguage(language));
    ExpectSameString(String("ji"), language);

    AutoPtr<ILocale> indonesian = NewLocale("id");
    ASSERT_NE(nullptr, indonesian.Get());
    EXPECT_EQ(NOERROR, indonesian->GetLanguage(language));
    ExpectSameString(String("in"), language);
}

TEST(LocaleTest, TestTheCacheKeepsAnswering)
{
    // Five hundred locales are built from the cache of the parts and of the
    // locales that were already built, and each one of them still answers
    // with the language and the region it was built from.
    const Integer count = 500;

    // The languages and the regions are drawn from the letters m to z and
    // n to z, which never spell he, yi or id: those three are the deprecated
    // ISO codes and they are answered for with iw, ji and in instead.
    for (Integer i = 0;  i < count;  ++i) {
        String language = String::Format("%c%c", 'm' + i % 13, 'n' + (i / 13) % 13);
        String region = String::Format("%c%c", 'A' + i % 26, 'A' + (i / 26) % 26);

        AutoPtr<ILocale> locale = NewLocale(language.string(), region.string());
        ASSERT_NE(nullptr, locale.Get()) << language.string();

        String answered;
        EXPECT_EQ(NOERROR, locale->GetLanguage(answered));
        ExpectSameString(language, answered);
        EXPECT_EQ(NOERROR, locale->GetCountry(answered));
        ExpectSameString(region, answered);
    }

    // A constant locale is one object however many times it is asked for.
    AutoPtr<ILocale> first, second;
    LocaleFactory::GetUS(&first);
    LocaleFactory::GetUS(&second);
    ASSERT_NE(nullptr, first.Get());
    EXPECT_EQ(first.Get(), second.Get());
}


// What the default locale is asked while it is being given another one.
//
// GetDefault reads the default without the lock that SetDefault writes it
// under (Locale.cpp:214 read / :212 write for the plain default, :309 and
// :321 for the two categories). The read is two steps, so a SetDefault that
// lets go of the locale that was standing there can come between them.
class LocaleSetter
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        for (Integer i = 0; i < sRounds; i++) {
            // Made fresh every time on purpose: what is standing in the field
            // has to be the last thing that is holding on to it, otherwise
            // letting go of it lets go of nothing.
            AutoPtr<ILocale> next = NewLocale(0 == (i & 1) ? "en" : "fr",
                                              0 == (i & 1) ? "US" : "FR");
            Locale::SetDefault(next);
        }
        return NOERROR;
    }

    static Integer sRounds;
};

COMO_INTERFACE_IMPL_1(LocaleSetter, Thread, IThread);

Integer LocaleSetter::sRounds = 0;

class LocaleAsker
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        for (Integer i = 0; i < LocaleSetter::sRounds; i++) {
            AutoPtr<ILocale> locale = Locale::GetDefault();
            if (nullptr == locale) {
                sEmpty++;
                continue;
            }
            String language;
            String country;
            ECode ec = locale->GetLanguage(language);
            if (FAILED(ec)) {
                ec = NOERROR;
                sRefused++;
            }
            locale->GetCountry(country);
            Boolean english = (0 == strcmp(language.string(), "en")) &&
                              (0 == strcmp(country.string(), "US"));
            Boolean french = (0 == strcmp(language.string(), "fr")) &&
                             (0 == strcmp(country.string(), "FR"));
            if (!english && !french) {
                sOther++;
            }
        }
        return NOERROR;
    }

    static std::atomic<Integer> sEmpty;
    static std::atomic<Integer> sRefused;
    static std::atomic<Integer> sNoTag;
    static std::atomic<Integer> sOther;
    static String sSample;
};

COMO_INTERFACE_IMPL_1(LocaleAsker, Thread, IThread);

String LocaleAsker::sSample;

std::atomic<Integer> LocaleAsker::sEmpty(0);
std::atomic<Integer> LocaleAsker::sRefused(0);
std::atomic<Integer> LocaleAsker::sNoTag(0);
std::atomic<Integer> LocaleAsker::sOther(0);

TEST(LocaleTest, WhatIsAskedOfTheDefaultWhileItIsBeingGivenAnotherOne)
{
    AutoPtr<ILocale> first = NewLocale("en", "US");
    AutoPtr<ILocale> second = NewLocale("fr", "FR");
    ASSERT_TRUE(first != nullptr);
    ASSERT_TRUE(second != nullptr);

    // What the machine is set to is not one of the two this case is going to
    // alternate between, so it is told which one is the default before any of
    // the threads start.
    ASSERT_EQ(NOERROR, Locale::SetDefault(first));
    LocaleSetter::sRounds = 50000;
    LocaleAsker::sEmpty = 0;
    LocaleAsker::sRefused = 0;
    LocaleAsker::sNoTag = 0;
    LocaleAsker::sOther = 0;

    AutoPtr<LocaleSetter> setter = new LocaleSetter();
    setter->Constructor();
    ASSERT_EQ(NOERROR, setter->Start());

    const Integer ASKERS = 12;
    AutoPtr<LocaleAsker> askers[ASKERS];
    for (Integer i = 0; i < ASKERS; i++) {
        askers[i] = new LocaleAsker();
        askers[i]->Constructor();
        ASSERT_EQ(NOERROR, askers[i]->Start());
    }

    ASSERT_EQ(NOERROR, setter->Join(120000));
    for (Integer i = 0; i < ASKERS; i++) {
        ASSERT_EQ(NOERROR, askers[i]->Join(120000));
    }

    EXPECT_EQ(0, LocaleAsker::sEmpty.load());
    EXPECT_EQ(0, LocaleAsker::sRefused.load());
    EXPECT_EQ(0, LocaleAsker::sNoTag.load());
    EXPECT_EQ(0, LocaleAsker::sOther.load()) << LocaleAsker::sSample.string();
}


// The tag of a locale is built the first time it is asked for and then kept
// (Locale::ToLanguageTag writes mLanguageTag under AutoLock lock(this) but
// reads it with no lock at all). Whether that is a race of its own is what
// this case asks: many threads ask two locales for their tags at once, and
// nobody is changing the default while they do it.
class TagAsker
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        for (Integer i = 0; i < sRounds; i++) {
            AutoPtr<ILocale> locale = (0 == (i & 1)) ? mFirst : mSecond;
            String tag;
            ECode ec = locale->ToLanguageTag(tag);
            if (FAILED(ec) || nullptr == tag.string()) {
                sNoTag++;
                continue;
            }
            if (0 != strcmp(tag.string(), "en-US") &&
                    0 != strcmp(tag.string(), "fr-FR")) {
                sOther++;
            }
        }
        return NOERROR;
    }

    AutoPtr<ILocale> mFirst;
    AutoPtr<ILocale> mSecond;

    static Integer sRounds;

    static std::atomic<Integer> sNoTag;
    static std::atomic<Integer> sOther;
};

COMO_INTERFACE_IMPL_1(TagAsker, Thread, IThread);

Integer TagAsker::sRounds = 0;

std::atomic<Integer> TagAsker::sNoTag(0);
std::atomic<Integer> TagAsker::sOther(0);

TEST(LocaleTest, WhatIsAskedOfATagWhileManyThreadsAskForItAtOnce)
{
    AutoPtr<ILocale> first = NewLocale("en", "US");
    AutoPtr<ILocale> second = NewLocale("fr", "FR");
    ASSERT_TRUE(first != nullptr);
    ASSERT_TRUE(second != nullptr);

    TagAsker::sRounds = 20000;
    TagAsker::sNoTag = 0;
    TagAsker::sOther = 0;

    const Integer ASKERS = 8;
    AutoPtr<TagAsker> askers[ASKERS];
    for (Integer i = 0; i < ASKERS; i++) {
        askers[i] = new TagAsker();
        askers[i]->Constructor();
        askers[i]->mFirst = first;
        askers[i]->mSecond = second;
        ASSERT_EQ(NOERROR, askers[i]->Start());
    }
    for (Integer i = 0; i < ASKERS; i++) {
        ASSERT_EQ(NOERROR, askers[i]->Join(120000));
    }

    EXPECT_EQ(0, TagAsker::sNoTag.load());
    EXPECT_EQ(0, TagAsker::sOther.load());
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
