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

// CDateFormatSymbols holds the words a date is written with in one place: the
// months, the days of the week, the halves of the day, the eras and the times
// of the world. A working out of dates asks for these rather than writing them
// into its pattern.
#include "como.core.ICloneable.h"
#include "como.text.CDateFormatSymbols.h"
#include "como.text.IDateFormatSymbols.h"
#include "como.util.CLocale.h"
#include "como.util.ILocale.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::ICloneable;
using como::core::IID_ICloneable;
using como::text::CDateFormatSymbols;
using como::text::IDateFormatSymbols;
using como::text::IID_IDateFormatSymbols;
using como::util::CLocale;
using como::util::IID_ILocale;
using como::util::ILocale;

static AutoPtr<ILocale> NewLocale(
    /* [in] */ const String& language,
    /* [in] */ const String& country)
{
    AutoPtr<ILocale> locale;
    EXPECT_EQ(NOERROR, CLocale::New(
            language, country, IID_ILocale, (IInterface**)&locale));
    return locale;
}

static AutoPtr<IDateFormatSymbols> NewSymbols(
    /* [in] */ ILocale* locale)
{
    AutoPtr<IDateFormatSymbols> symbols;
    EXPECT_EQ(NOERROR, CDateFormatSymbols::New(
            locale, IID_IDateFormatSymbols, (IInterface**)&symbols));
    return symbols;
}

TEST(DateFormatSymbolsTest, WordsOfThePlaceAreAnswered)
{
    AutoPtr<ILocale> locale = NewLocale(String("en"), String("US"));
    ASSERT_TRUE(locale != nullptr);

    AutoPtr<IDateFormatSymbols> symbols = NewSymbols(locale);
    ASSERT_TRUE(symbols != nullptr);

    Array<String> months;
    Array<String>* monthsHeld = nullptr;
    ASSERT_EQ(NOERROR, symbols->GetMonths(&monthsHeld));
    if (nullptr != monthsHeld) { months = *monthsHeld; delete monthsHeld; }
    ASSERT_LE(12, months.GetLength());
    EXPECT_STREQ("January", months[0].string());
    EXPECT_STREQ("December", months[11].string());

    Array<String> shortMonths;
    Array<String>* shortMonthsHeld = nullptr;
    ASSERT_EQ(NOERROR, symbols->GetShortMonths(&shortMonthsHeld));
    if (nullptr != shortMonthsHeld) { shortMonths = *shortMonthsHeld; delete shortMonthsHeld; }
    ASSERT_LE(12, shortMonths.GetLength());
    EXPECT_STREQ("Jan", shortMonths[0].string());

    // The week holds one day more than it is long: the first place stands for
    // no day at all, the days being counted from one
    Array<String> weekdays;
    Array<String>* weekdaysHeld = nullptr;
    ASSERT_EQ(NOERROR, symbols->GetWeekdays(&weekdaysHeld));
    if (nullptr != weekdaysHeld) { weekdays = *weekdaysHeld; delete weekdaysHeld; }
    ASSERT_LE(8, weekdays.GetLength());
    EXPECT_TRUE(weekdays[0].IsEmpty());
    EXPECT_STREQ("Sunday", weekdays[1].string());

    Array<String> shortWeekdays;
    Array<String>* shortWeekdaysHeld = nullptr;
    ASSERT_EQ(NOERROR, symbols->GetShortWeekdays(&shortWeekdaysHeld));
    if (nullptr != shortWeekdaysHeld) { shortWeekdays = *shortWeekdaysHeld; delete shortWeekdaysHeld; }
    ASSERT_LE(8, shortWeekdays.GetLength());
    EXPECT_STREQ("Sun", shortWeekdays[1].string());

    Array<String> ampms;
    Array<String>* ampmsHeld = nullptr;
    ASSERT_EQ(NOERROR, symbols->GetAmPmStrings(&ampmsHeld));
    if (nullptr != ampmsHeld) { ampms = *ampmsHeld; delete ampmsHeld; }
    ASSERT_LE(2, ampms.GetLength());
    EXPECT_STREQ("AM", ampms[0].string());
    EXPECT_STREQ("PM", ampms[1].string());

    Array<String> eras;
    Array<String>* erasHeld = nullptr;
    ASSERT_EQ(NOERROR, symbols->GetEras(&erasHeld));
    if (nullptr != erasHeld) { eras = *erasHeld; delete erasHeld; }
    EXPECT_FALSE(eras.IsNull());

    // The letters a pattern is written with, in the order they are read
    String localPatternChars;
    ASSERT_EQ(NOERROR, symbols->GetLocalPatternChars(localPatternChars));
    EXPECT_FALSE(localPatternChars.IsEmpty());
    EXPECT_TRUE(localPatternChars.StartsWith(String("GyMdkHmsSEDFwWahKz")));
}

TEST(DateFormatSymbolsTest, TimesOfTheWorldAreAnswered)
{
    AutoPtr<IDateFormatSymbols> symbols = NewSymbols(nullptr);
    ASSERT_TRUE(symbols != nullptr);

    Array<Array<String>> zoneStrings;
    Array<Array<String>>* zoneStringsHeld = nullptr;
    ASSERT_EQ(NOERROR, symbols->GetZoneStrings(&zoneStringsHeld));
    if (nullptr != zoneStringsHeld) { zoneStrings = *zoneStringsHeld; delete zoneStringsHeld; }
    ASSERT_FALSE(zoneStrings.IsNull());
    ASSERT_LT(0, zoneStrings.GetLength());

    // Each time of the world is told by its mark, its long name and its short
    // one, and the other names it goes by
    ASSERT_LE(2, zoneStrings[0].GetLength());
    EXPECT_FALSE(zoneStrings[0][0].IsEmpty());
}

TEST(DateFormatSymbolsTest, WordsCanBeStatedAndReadBack)
{
    AutoPtr<IDateFormatSymbols> symbols = NewSymbols(nullptr);
    ASSERT_TRUE(symbols != nullptr);

    Array<String> months = { String("First"), String("Second") };
    EXPECT_EQ(NOERROR, symbols->SetMonths(months));

    Array<String> actual;
    Array<String>* actualHeld = nullptr;
    ASSERT_EQ(NOERROR, symbols->GetMonths(&actualHeld));
    if (nullptr != actualHeld) { actual = *actualHeld; delete actualHeld; }
    ASSERT_EQ(2, actual.GetLength());
    EXPECT_STREQ("First", actual[0].string());
    EXPECT_STREQ("Second", actual[1].string());

    Array<String> shortMonths = { String("1st"), String("2nd"), String("3rd") };
    EXPECT_EQ(NOERROR, symbols->SetShortMonths(shortMonths));
    ASSERT_EQ(NOERROR, symbols->GetShortMonths(&actualHeld));
    if (nullptr != actualHeld) { actual = *actualHeld; delete actualHeld; }
    ASSERT_EQ(3, actual.GetLength());
    EXPECT_STREQ("3rd", actual[2].string());

    Array<String> weekdays = { String(), String("Funday"), String("Sadday") };
    EXPECT_EQ(NOERROR, symbols->SetWeekdays(weekdays));
    ASSERT_EQ(NOERROR, symbols->GetWeekdays(&actualHeld));
    if (nullptr != actualHeld) { actual = *actualHeld; delete actualHeld; }
    ASSERT_EQ(3, actual.GetLength());
    EXPECT_STREQ("Funday", actual[1].string());

    Array<String> shortWeekdays = { String("Fun"), String("Sad") };
    EXPECT_EQ(NOERROR, symbols->SetShortWeekdays(shortWeekdays));
    ASSERT_EQ(NOERROR, symbols->GetShortWeekdays(&actualHeld));
    if (nullptr != actualHeld) { actual = *actualHeld; delete actualHeld; }
    ASSERT_EQ(2, actual.GetLength());
    EXPECT_STREQ("Sad", actual[1].string());

    Array<String> ampms = { String("a.m."), String("p.m.") };
    EXPECT_EQ(NOERROR, symbols->SetAmPmStrings(ampms));
    ASSERT_EQ(NOERROR, symbols->GetAmPmStrings(&actualHeld));
    if (nullptr != actualHeld) { actual = *actualHeld; delete actualHeld; }
    ASSERT_EQ(2, actual.GetLength());
    EXPECT_STREQ("p.m.", actual[1].string());

    Array<String> eras = { String("Before"), String("After") };
    EXPECT_EQ(NOERROR, symbols->SetEras(eras));
    ASSERT_EQ(NOERROR, symbols->GetEras(&actualHeld));
    if (nullptr != actualHeld) { actual = *actualHeld; delete actualHeld; }
    ASSERT_EQ(2, actual.GetLength());
    EXPECT_STREQ("After", actual[1].string());

    EXPECT_EQ(NOERROR, symbols->SetLocalPatternChars(String("abc")));
    String localPatternChars;
    ASSERT_EQ(NOERROR, symbols->GetLocalPatternChars(localPatternChars));
    EXPECT_STREQ("abc", localPatternChars.string());

    // A time of the world is told in five words: its mark, the long and the
    // short name it goes by in the winter and in the summer
    Array<Array<String>> zoneStrings = { Array<String> {
            String("UTC"), String("Universal Time"), String("UT"),
            String("Universal Time"), String("UT") } };
    EXPECT_EQ(NOERROR, symbols->SetZoneStrings(zoneStrings));

    Array<Array<String>> actualZones;
    Array<Array<String>>* actualZonesHeld = nullptr;
    ASSERT_EQ(NOERROR, symbols->GetZoneStrings(&actualZonesHeld));
    if (nullptr != actualZonesHeld) { actualZones = *actualZonesHeld; delete actualZonesHeld; }
    ASSERT_EQ(1, actualZones.GetLength());
    EXPECT_STREQ("UTC", actualZones[0][0].string());
}

TEST(DateFormatSymbolsTest, EqualsComparesTheWords)
{
    AutoPtr<ILocale> locale = NewLocale(String("en"), String("US"));
    ASSERT_TRUE(locale != nullptr);

    AutoPtr<IDateFormatSymbols> symbols = NewSymbols(locale);
    AutoPtr<IDateFormatSymbols> sameWords = NewSymbols(locale);
    ASSERT_TRUE(symbols != nullptr && sameWords != nullptr);

    Boolean same = false;
    ASSERT_EQ(NOERROR, IObject::Probe(symbols)->Equals(sameWords, same));
    EXPECT_TRUE(same);

    // One word is enough to make them two places, not one
    Array<String> months = { String("January"), String("February") };
    EXPECT_EQ(NOERROR, sameWords->SetMonths(months));

    same = true;
    ASSERT_EQ(NOERROR, IObject::Probe(symbols)->Equals(sameWords, same));
    EXPECT_FALSE(same);

    same = true;
    ASSERT_EQ(NOERROR, IObject::Probe(symbols)->Equals(nullptr, same));
    EXPECT_FALSE(same);

    Long hash = 0, sameHash = 0;
    ASSERT_EQ(NOERROR, IObject::Probe(symbols)->GetHashCode(hash));
    ASSERT_EQ(NOERROR, IObject::Probe(symbols)->GetHashCode(sameHash));
    EXPECT_EQ(hash, sameHash);
}

TEST(DateFormatSymbolsTest, ObjectsAreIndependent)
{
    AutoPtr<IDateFormatSymbols> first = NewSymbols(nullptr);
    AutoPtr<IDateFormatSymbols> second = NewSymbols(nullptr);
    ASSERT_TRUE(first != nullptr && second != nullptr);

    Array<String> months = { String("First") };
    EXPECT_EQ(NOERROR, first->SetMonths(months));

    Array<String> actual;
    Array<String>* actualHeld = nullptr;
    ASSERT_EQ(NOERROR, first->GetMonths(&actualHeld));
    if (nullptr != actualHeld) { actual = *actualHeld; delete actualHeld; }
    ASSERT_EQ(1, actual.GetLength());

    ASSERT_EQ(NOERROR, second->GetMonths(&actualHeld));
    if (nullptr != actualHeld) { actual = *actualHeld; delete actualHeld; }
    EXPECT_LT(1, actual.GetLength());
}

TEST(DateFormatSymbolsTest, InterfacesAreProbeable)
{
    AutoPtr<IDateFormatSymbols> symbols = NewSymbols(nullptr);
    ASSERT_TRUE(symbols != nullptr);

    EXPECT_TRUE(IDateFormatSymbols::Probe(symbols) != nullptr);
    EXPECT_TRUE(symbols->Probe(IID_IDateFormatSymbols) != nullptr);
    EXPECT_TRUE(symbols->Probe(IID_ICloneable) != nullptr);
    EXPECT_TRUE(IDateFormatSymbols::Probe(nullptr) == nullptr);

    String desc;
    ASSERT_EQ(NOERROR, IObject::Probe(symbols)->ToString(desc));
    EXPECT_FALSE(desc.IsNull());
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
