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

#include "como/core/AutoLock.h"
#include "como/core/CoreUtils.h"
#include "como/text/CDateFormatSymbols.h"
#include "como/text/DateFormatSymbols.h"
#include "como/util/Arrays.h"
#include "como/util/CLocale.h"
#include "como/util/TimeZone.h"
#include "como/util/concurrent/CConcurrentHashMap.h"
#include "como.util.IMap.h"
#include "como.util.ITimeZone.h"
#include "libcore/icu/ICU.h"
#include "libcore/icu/LocaleData.h"
#include "libcore/icu/TimeZoneNames.h"

using como::core::AutoLock;
using como::core::CoreUtils;
using como::core::IID_ICloneable;
using como::io::IID_ISerializable;
using como::util::Arrays;
using como::util::CLocale;
using como::util::IMap;
using como::util::ITimeZone;
using como::util::TimeZone;
using como::util::concurrent::CConcurrentHashMap;
using como::util::concurrent::IID_IConcurrentMap;
using libcore::icu::ICU;
using libcore::icu::LocaleData;
using libcore::icu::TimeZoneNames;

namespace como {
namespace text {

namespace {

/*
 * java's array of month names has a thirteenth place, for the thirteenth month
 * a calendar may have; what stands there is the empty word. The data this comes
 * from names twelve, so the place is added here rather than being left out.
 */
Array<String> WithPlaces(
    /* [in] */ Integer places,
    /* [in] */ const Array<String>& names)
{
    if (names.IsNull()) {
        return names;
    }
    if (names.GetLength() == places) {
        return names;
    }
    Array<String> grown(places);

    if (grown.IsNull()) {
        return grown;
    }
    Integer held = names.GetLength();
    for (Integer i = 0;  i < held && i < places;  i++) {
        grown[i] = names[i];
    }
    for (Integer i = held;  i < places;  i++) {
        grown[i] = String("");
    }
    return grown;
}

} // anonymous namespace


const String DateFormatSymbols::sPatternChars("GyMdkHmsSEDFwWahKzZYuXLc");

static AutoPtr<IConcurrentMap> CreateCachedInstances()
{
    AutoPtr<IConcurrentMap> map;
    CConcurrentHashMap::New(3, IID_IConcurrentMap, (IInterface**)&map);
    return map;
}

AutoPtr<IConcurrentMap> DateFormatSymbols::GetCachedInstances()
{
    static AutoPtr<IConcurrentMap> sCachedInstances = CreateCachedInstances();
    return sCachedInstances;
}

COMO_INTERFACE_IMPL_3(DateFormatSymbols, SyncObject, IDateFormatSymbols, ISerializable, ICloneable);

ECode DateFormatSymbols::Constructor()
{
    InitializeData(CLocale::GetDefault(CLocale::Category::GetFORMAT()));
    return NOERROR;
}

ECode DateFormatSymbols::Constructor(
    /* [in] */ ILocale* locale)
{
    InitializeData(locale);
    return NOERROR;
}

Array<ILocale*> DateFormatSymbols::GetAvailableLocales()
{
    return ICU::GetAvailableLocales();
}

AutoPtr<IDateFormatSymbols> DateFormatSymbols::GetInstance()
{
    return GetInstance(CLocale::GetDefault(CLocale::Category::GetFORMAT()));
}

AutoPtr<IDateFormatSymbols> DateFormatSymbols::GetInstance(
    /* [in] */ ILocale* locale)
{
    AutoPtr<IDateFormatSymbols> clone =
        (IDateFormatSymbols*)CoreUtils::Clone(GetCachedInstance(locale), IID_IDateFormatSymbols)
            .Get();
    return clone;
}

AutoPtr<IDateFormatSymbols> DateFormatSymbols::GetInstanceRef(
    /* [in] */ ILocale* locale)
{
    return GetCachedInstance(locale);
}

AutoPtr<IDateFormatSymbols> DateFormatSymbols::GetCachedInstance(
    /* [in] */ ILocale* locale)
{
    AutoPtr<IConcurrentMap> cachedInstances = GetCachedInstances();
    AutoPtr<IInterface> v;
    IMap::Probe(cachedInstances)->Get(locale, v);
    AutoPtr<IDateFormatSymbols> ref = std::move(v);
    if (nullptr == ref) {
        CDateFormatSymbols::New(locale, IID_IDateFormatSymbols, (IInterface**)&ref);
        AutoPtr<IDateFormatSymbols> x;
        cachedInstances->PutIfAbsent(locale, ref, (IInterface**)&x);
        if (nullptr != x) {
            ref = x;
        }
    }
    return ref;
}

ECode DateFormatSymbols::GetEras(
    /* [out, callee] */ Array<String>** eras)
{
    VALIDATE_NOT_NULL(eras);

    return Arrays::CopyOf(mEras, mEras.GetLength(), eras);
}

ECode DateFormatSymbols::SetEras(
    /* [in] */ const Array<String>& newEras)
{

    Array<String>* mErasHeld = nullptr;
    Arrays::CopyOf(newEras, newEras.GetLength(), &mErasHeld);
    if (nullptr != mErasHeld) {
        mEras = *mErasHeld;
        delete mErasHeld;
    }
    VOLATILE_SET(mCachedHashCode, 0);
    return NOERROR;
}

ECode DateFormatSymbols::GetMonths(
    /* [out, callee] */ Array<String>** months)
{
    VALIDATE_NOT_NULL(months);

    return Arrays::CopyOf(mMonths, mMonths.GetLength(), months);
}

ECode DateFormatSymbols::SetMonths(
    /* [in] */ const Array<String>& newMonths)
{
    // java refuses a set of months that is not the thirteen a calendar may
    // name, rather than taking what fits.

    Array<String>* mMonthsHeld = nullptr;
    Arrays::CopyOf(newMonths, newMonths.GetLength(), &mMonthsHeld);
    if (nullptr != mMonthsHeld) {
        mMonths = *mMonthsHeld;
        delete mMonthsHeld;
    }
    VOLATILE_SET(mCachedHashCode, 0);
    return NOERROR;
}

ECode DateFormatSymbols::GetShortMonths(
    /* [out, callee] */ Array<String>** months)
{
    VALIDATE_NOT_NULL(months);

    return Arrays::CopyOf(mShortMonths, mShortMonths.GetLength(), months);
}

ECode DateFormatSymbols::SetShortMonths(
    /* [in] */ const Array<String>& newShortMonths)
{

    Array<String>* mShortMonthsHeld = nullptr;
    Arrays::CopyOf(newShortMonths, newShortMonths.GetLength(), &mShortMonthsHeld);
    if (nullptr != mShortMonthsHeld) {
        mShortMonths = *mShortMonthsHeld;
        delete mShortMonthsHeld;
    }
    VOLATILE_SET(mCachedHashCode, 0);
    return NOERROR;
}

ECode DateFormatSymbols::GetWeekdays(
    /* [out, callee] */ Array<String>** weekdays)
{
    VALIDATE_NOT_NULL(weekdays);

    return Arrays::CopyOf(mWeekdays, mWeekdays.GetLength(), weekdays);
}

ECode DateFormatSymbols::SetWeekdays(
    /* [in] */ const Array<String>& newWeekdays)
{

    Array<String>* mWeekdaysHeld = nullptr;
    Arrays::CopyOf(newWeekdays, newWeekdays.GetLength(), &mWeekdaysHeld);
    if (nullptr != mWeekdaysHeld) {
        mWeekdays = *mWeekdaysHeld;
        delete mWeekdaysHeld;
    }
    VOLATILE_SET(mCachedHashCode, 0);
    return NOERROR;
}

ECode DateFormatSymbols::GetShortWeekdays(
    /* [out, callee] */ Array<String>** weekdays)
{
    VALIDATE_NOT_NULL(weekdays);

    return Arrays::CopyOf(mShortWeekdays, mShortWeekdays.GetLength(), weekdays);
}

ECode DateFormatSymbols::SetShortWeekdays(
    /* [in] */ const Array<String>& newShortWeekdays)
{

    Array<String>* mShortWeekdaysHeld = nullptr;
    Arrays::CopyOf(newShortWeekdays, newShortWeekdays.GetLength(), &mShortWeekdaysHeld);
    if (nullptr != mShortWeekdaysHeld) {
        mShortWeekdays = *mShortWeekdaysHeld;
        delete mShortWeekdaysHeld;
    }
    VOLATILE_SET(mCachedHashCode, 0);
    return NOERROR;
}

ECode DateFormatSymbols::GetAmPmStrings(
    /* [out, callee] */ Array<String>** ampm)
{
    VALIDATE_NOT_NULL(ampm);

    return Arrays::CopyOf(mAmpms, mAmpms.GetLength(), ampm);
}

ECode DateFormatSymbols::SetAmPmStrings(
    /* [in] */ const Array<String>& newAmpms)
{
    Array<String>* mAmpmsHeld = nullptr;
    Arrays::CopyOf(newAmpms, newAmpms.GetLength(), &mAmpmsHeld);
    if (nullptr != mAmpmsHeld) {
        mAmpms = *mAmpmsHeld;
        delete mAmpmsHeld;
    }
    VOLATILE_SET(mCachedHashCode, 0);
    return NOERROR;
}

ECode DateFormatSymbols::GetZoneStrings(
    /* [out, callee] */ Array<Array<String>>** zoneStrings)
{
    VALIDATE_NOT_NULL(zoneStrings);

    *zoneStrings = new Array<Array<String>>(GetZoneStringsImpl(true));
    return NOERROR;
}

ECode DateFormatSymbols::SetZoneStrings(
    /* [in] */ const Array<Array<String>>& newZoneStrings)
{
    Array<Array<String>> aCopy(newZoneStrings.GetLength());
    for (Integer i = 0; i < newZoneStrings.GetLength(); ++i) {
        Integer len = newZoneStrings[i].GetLength();
        if (len < 5) {
            return E_ILLEGAL_ARGUMENT_EXCEPTION;
        }
        Array<String>* aCopyHeld = nullptr;
        Arrays::CopyOf(newZoneStrings[i], len, &aCopyHeld);
        if (nullptr != aCopyHeld) {
            aCopy[i] = *aCopyHeld;
            delete aCopyHeld;
        }
    }
    mZoneStrings = aCopy;
    mIsZoneStringsSet = true;
    return NOERROR;
}

ECode DateFormatSymbols::GetLocalPatternChars(
    /* [out] */ String& localPatternChars)
{
    localPatternChars = mLocalPatternChars;
    return NOERROR;
}

ECode DateFormatSymbols::SetLocalPatternChars(
    /* [in] */ const String& newLocalPatternChars)
{
    mLocalPatternChars = newLocalPatternChars;
    VOLATILE_SET(mCachedHashCode, 0);
    return NOERROR;
}

Array<String> DateFormatSymbols::GetTinyMonths()
{
    return mTinyMonths;
}

Array<String> DateFormatSymbols::GetStandAloneMonths()
{
    return mStandAloneMonths;
}

Array<String> DateFormatSymbols::GetShortStandAloneMonths()
{
    return mShortStandAloneMonths;
}

Array<String> DateFormatSymbols::GetTinyStandAloneMonths()
{
    return mTinyStandAloneMonths;
}

Array<String> DateFormatSymbols::GetTinyWeekdays()
{
    return mTinyWeekdays;
}

Array<String> DateFormatSymbols::GetStandAloneWeekdays()
{
    return mStandAloneWeekdays;
}

Array<String> DateFormatSymbols::GetShortStandAloneWeekdays()
{
    return mShortStandAloneWeekdays;
}

Array<String> DateFormatSymbols::GetTinyStandAloneWeekdays()
{
    return mTinyStandAloneWeekdays;
}

ECode DateFormatSymbols::CloneImpl(
    /* [in] */ IDateFormatSymbols* newObj)
{
    DateFormatSymbols* other = (DateFormatSymbols*)newObj;
    CopyMembers(this, other);
    return NOERROR;
}

ECode DateFormatSymbols::GetHashCode(
    /* [out] */ Long& hash)
{
    VOLATILE_GET(hash, mCachedHashCode);
    if (hash == 0) {
        hash = 5;
        hash = 11 * hash + Arrays::GetHashCode(mEras);
        hash = 11 * hash + Arrays::GetHashCode(mMonths);
        hash = 11 * hash + Arrays::GetHashCode(mShortMonths);
        hash = 11 * hash + Arrays::GetHashCode(mWeekdays);
        hash = 11 * hash + Arrays::GetHashCode(mShortWeekdays);
        hash = 11 * hash + Arrays::GetHashCode(mAmpms);
        hash = 11 * hash + mLocalPatternChars.GetHashCode();
        VOLATILE_SET(mCachedHashCode, hash);
    }

    return NOERROR;
}

ECode DateFormatSymbols::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& same)
{
    DateFormatSymbols* other = (DateFormatSymbols*)IDateFormatSymbols::Probe(obj);
    if (this == other) {
        same = true;
        return NOERROR;
    }
    if (nullptr == other) {
        same = false;
        return NOERROR;
    }
    if (!(Arrays::Equals(mEras, other->mEras) && Arrays::Equals(mMonths, other->mMonths) &&
          Arrays::Equals(mShortMonths, other->mShortMonths) &&
          Arrays::Equals(mTinyMonths, other->mTinyMonths) &&
          Arrays::Equals(mWeekdays, other->mWeekdays) &&
          Arrays::Equals(mShortWeekdays, other->mShortWeekdays) &&
          Arrays::Equals(mTinyWeekdays, other->mTinyWeekdays) &&
          Arrays::Equals(mStandAloneMonths, other->mStandAloneMonths) &&
          Arrays::Equals(mShortStandAloneMonths, other->mShortStandAloneMonths) &&
          Arrays::Equals(mTinyStandAloneMonths, other->mTinyStandAloneMonths) &&
          Arrays::Equals(mStandAloneWeekdays, other->mStandAloneWeekdays) &&
          Arrays::Equals(mShortStandAloneWeekdays, other->mShortStandAloneWeekdays) &&
          Arrays::Equals(mTinyStandAloneWeekdays, other->mTinyStandAloneWeekdays) &&
          Arrays::Equals(mAmpms, other->mAmpms) &&
          mLocalPatternChars.Equals(other->mLocalPatternChars))) {
        same = false;
        return NOERROR;
    }
    if (!mIsZoneStringsSet && !other->mIsZoneStringsSet &&
        Object::Equals(mLocale, other->mLocale)) {
        same = true;
        return NOERROR;
    }
    same = Arrays::DeepEquals(GetZoneStringsWrapper(), other->GetZoneStringsWrapper());
    return NOERROR;
}

void DateFormatSymbols::InitializeData(
    /* [in] */ ILocale* desiredLocale)
{
    mLocale = desiredLocale;

    AutoPtr<IInterface> v;
    IMap::Probe(GetCachedInstances())->Get(mLocale, v);
    AutoPtr<IDateFormatSymbols> ref = std::move(v);
    if (nullptr != ref) {
        CopyMembers((DateFormatSymbols*)ref.Get(), this);
        return;
    }
    mLocale = LocaleData::MapInvalidAndNullLocales(mLocale);
    AutoPtr<ILocaleData> localeData;
    // The names below are all asked of the data: one that could not be read
    // leaves what the object already has rather than being read through.
    if (FAILED(LocaleData::Get(mLocale, &localeData)) || (nullptr == localeData)) {
        return;
    }

    Array<String>* mErasHeld = nullptr;
    localeData->GetEras(&mErasHeld);
    if (nullptr != mErasHeld) {
        mEras = *mErasHeld;
        delete mErasHeld;
    }

    Array<String>* mMonthsHeld = nullptr;
    localeData->GetLongMonthNames(&mMonthsHeld);
    if (nullptr != mMonthsHeld) {
        mMonths = WithPlaces(13, *mMonthsHeld);
        delete mMonthsHeld;
    }
    Array<String>* mShortMonthsHeld = nullptr;
    localeData->GetShortMonthNames(&mShortMonthsHeld);
    if (nullptr != mShortMonthsHeld) {
        mShortMonths = WithPlaces(13, *mShortMonthsHeld);
        delete mShortMonthsHeld;
    }

    Array<String>* mAmpmsHeld = nullptr;
    localeData->GetAmPm(&mAmpmsHeld);
    if (nullptr != mAmpmsHeld) {
        mAmpms = *mAmpmsHeld;
        delete mAmpmsHeld;
    }
    mLocalPatternChars = sPatternChars;

    Array<String>* mWeekdaysHeld = nullptr;
    localeData->GetLongWeekdayNames(&mWeekdaysHeld);
    if (nullptr != mWeekdaysHeld) {
        mWeekdays = *mWeekdaysHeld;
        delete mWeekdaysHeld;
    }
    Array<String>* mShortWeekdaysHeld = nullptr;
    localeData->GetShortWeekdayNames(&mShortWeekdaysHeld);
    if (nullptr != mShortWeekdaysHeld) {
        mShortWeekdays = *mShortWeekdaysHeld;
        delete mShortWeekdaysHeld;
    }

    InitializeSupplementaryData(localeData);
}

void DateFormatSymbols::InitializeSupplementaryData(
    /* [in] */ ILocaleData* localeData)
{
    Array<String>* mTinyMonthsHeld = nullptr;
    localeData->GetTinyMonthNames(&mTinyMonthsHeld);
    if (nullptr != mTinyMonthsHeld) {
        mTinyMonths = *mTinyMonthsHeld;
        delete mTinyMonthsHeld;
    }
    Array<String>* mTinyWeekdaysHeld = nullptr;
    localeData->GetTinyWeekdayNames(&mTinyWeekdaysHeld);
    if (nullptr != mTinyWeekdaysHeld) {
        mTinyWeekdays = *mTinyWeekdaysHeld;
        delete mTinyWeekdaysHeld;
    }

    Array<String>* mStandAloneMonthsHeld = nullptr;
    localeData->GetLongStandAloneMonthNames(&mStandAloneMonthsHeld);
    if (nullptr != mStandAloneMonthsHeld) {
        mStandAloneMonths = *mStandAloneMonthsHeld;
        delete mStandAloneMonthsHeld;
    }
    Array<String>* mShortStandAloneMonthsHeld = nullptr;
    localeData->GetShortStandAloneMonthNames(&mShortStandAloneMonthsHeld);
    if (nullptr != mShortStandAloneMonthsHeld) {
        mShortStandAloneMonths = *mShortStandAloneMonthsHeld;
        delete mShortStandAloneMonthsHeld;
    }
    Array<String>* mTinyStandAloneMonthsHeld = nullptr;
    localeData->GetTinyStandAloneMonthNames(&mTinyStandAloneMonthsHeld);
    if (nullptr != mTinyStandAloneMonthsHeld) {
        mTinyStandAloneMonths = *mTinyStandAloneMonthsHeld;
        delete mTinyStandAloneMonthsHeld;
    }

    Array<String>* mStandAloneWeekdaysHeld = nullptr;
    localeData->GetLongStandAloneWeekdayNames(&mStandAloneWeekdaysHeld);
    if (nullptr != mStandAloneWeekdaysHeld) {
        mStandAloneWeekdays = *mStandAloneWeekdaysHeld;
        delete mStandAloneWeekdaysHeld;
    }
    Array<String>* mShortStandAloneWeekdaysHeld = nullptr;
    localeData->GetShortStandAloneWeekdayNames(&mShortStandAloneWeekdaysHeld);
    if (nullptr != mShortStandAloneWeekdaysHeld) {
        mShortStandAloneWeekdays = *mShortStandAloneWeekdaysHeld;
        delete mShortStandAloneWeekdaysHeld;
    }
    Array<String>* mTinyStandAloneWeekdaysHeld = nullptr;
    localeData->GetTinyStandAloneWeekdayNames(&mTinyStandAloneWeekdaysHeld);
    if (nullptr != mTinyStandAloneWeekdaysHeld) {
        mTinyStandAloneWeekdays = *mTinyStandAloneWeekdaysHeld;
        delete mTinyStandAloneWeekdaysHeld;
    }
}

Integer DateFormatSymbols::GetZoneIndex(
    /* [in] */ const String& ID)
{
    Array<Array<String>> zoneStrings = GetZoneStringsWrapper();

    if (mLastZoneIndex < zoneStrings.GetLength() && ID.Equals(zoneStrings[mLastZoneIndex][0])) {
        return mLastZoneIndex;
    }

    for (Integer index = 0; index < zoneStrings.GetLength(); index++) {
        if (ID.Equals(zoneStrings[index][0])) {
            mLastZoneIndex = index;
            return index;
        }
    }

    return -1;
}

Array<Array<String>> DateFormatSymbols::GetZoneStringsWrapper()
{
    CoclassID cid;
    GetCoclassID(cid);
    if (cid != CID_CDateFormatSymbols) {
        Array<Array<String>> zoneStrings;
        Array<Array<String>>* zoneStringsHeld = nullptr;
        GetZoneStrings(&zoneStringsHeld);
        if (nullptr != zoneStringsHeld) {
            zoneStrings = *zoneStringsHeld;
            delete zoneStringsHeld;
        }
        return zoneStrings;
    } else {
        return GetZoneStringsImpl(false);
    }
}

Array<Array<String>> DateFormatSymbols::InternalZoneStrings()
{
    AutoLock lock(this);
    if (mZoneStrings.IsNull()) {
        Array<Array<String>>* mZoneStringsHeld = nullptr;
        TimeZoneNames::GetZoneStrings(mLocale, &mZoneStringsHeld);
        if (nullptr != mZoneStringsHeld) {
            mZoneStrings = *mZoneStringsHeld;
            delete mZoneStringsHeld;
        }
        /**
         * A row is the id of a zone and its four names, and a zone this tree
         * has no data for cannot be made - `GetTimeZone` then answers nothing,
         * which used to be read through. A name it could not be given stays
         * nothing, which is what the caller reads as "no name" anyway.
         */
        for (Array<String> zone : mZoneStrings) {
            if (zone.GetLength() < 5) {
                continue;
            }
            String id = zone[0];
            if (id.IsNull()) {
                continue;
            }
            if (zone[1].IsNull() || zone[2].IsNull() ||
                    zone[3].IsNull() || zone[4].IsNull()) {
                AutoPtr<ITimeZone> tz;
                TimeZone::GetTimeZone(id, &tz);
                if (nullptr == tz) {
                    continue;
                }
                if (zone[1].IsNull()) {
                    tz->GetDisplayName(false, ITimeZone::LONG, mLocale, zone[1]);
                }
                if (zone[2].IsNull()) {
                    tz->GetDisplayName(false, ITimeZone::SHORT, mLocale, zone[2]);
                }
                if (zone[3].IsNull()) {
                    tz->GetDisplayName(true, ITimeZone::LONG, mLocale, zone[3]);
                }
                if (zone[4].IsNull()) {
                    tz->GetDisplayName(true, ITimeZone::SHORT, mLocale, zone[4]);
                }
            }
        }
    }
    return mZoneStrings;
}

Array<Array<String>> DateFormatSymbols::GetZoneStringsImpl(
    /* [in] */ Boolean needsCopy)
{
    Array<Array<String>> zoneStrings = InternalZoneStrings();

    if (!needsCopy) {
        return zoneStrings;
    }

    Integer len = zoneStrings.GetLength();
    Array<Array<String>> aCopy(len);
    for (Integer i = 0; i < len; i++) {
        Array<String>* aCopyHeld = nullptr;
        Arrays::CopyOf(zoneStrings[i], zoneStrings[i].GetLength(), &aCopyHeld);
        if (nullptr != aCopyHeld) {
            aCopy[i] = *aCopyHeld;
            delete aCopyHeld;
        }
    }
    return aCopy;
}

void DateFormatSymbols::CopyMembers(
    /* [in] */ DateFormatSymbols* src,
    /* [in] */ DateFormatSymbols* dst)
{
    /**
     * Every one of these is an argument the callee looks after: Arrays
     * hands back a place of its own making, so the copy is taken out of
     * it here and the place itself is given back.
     */
    {
        Array<String>* held = nullptr;
        Arrays::CopyOf(src->mEras, src->mEras.GetLength(), &held);
        if (nullptr != held) {
            dst->mEras = *held;
            delete held;
        }
    }
    {
        Array<String>* held = nullptr;
        Arrays::CopyOf(src->mMonths, src->mMonths.GetLength(), &held);
        if (nullptr != held) {
            dst->mMonths = *held;
            delete held;
        }
    }
    {
        Array<String>* held = nullptr;
        Arrays::CopyOf(src->mShortMonths, src->mShortMonths.GetLength(), &held);
        if (nullptr != held) {
            dst->mShortMonths = *held;
            delete held;
        }
    }
    {
        Array<String>* held = nullptr;
        Arrays::CopyOf(src->mWeekdays, src->mWeekdays.GetLength(), &held);
        if (nullptr != held) {
            dst->mWeekdays = *held;
            delete held;
        }
    }
    {
        Array<String>* held = nullptr;
        Arrays::CopyOf(src->mShortWeekdays, src->mShortWeekdays.GetLength(), &held);
        if (nullptr != held) {
            dst->mShortWeekdays = *held;
            delete held;
        }
    }
    {
        Array<String>* held = nullptr;
        Arrays::CopyOf(src->mAmpms, src->mAmpms.GetLength(), &held);
        if (nullptr != held) {
            dst->mAmpms = *held;
            delete held;
        }
    }
    if (!src->mZoneStrings.IsNull()) {
        dst->mZoneStrings = src->GetZoneStringsImpl(true);
    }
    dst->mLocalPatternChars = src->mLocalPatternChars;

    dst->mTinyMonths = src->mTinyMonths;
    dst->mTinyWeekdays = src->mTinyWeekdays;

    dst->mStandAloneMonths = src->mStandAloneMonths;
    dst->mShortStandAloneMonths = src->mShortStandAloneMonths;
    dst->mTinyStandAloneMonths = src->mTinyStandAloneMonths;

    dst->mStandAloneWeekdays = src->mStandAloneWeekdays;
    dst->mShortStandAloneWeekdays = src->mShortStandAloneWeekdays;
    dst->mTinyStandAloneWeekdays = src->mTinyStandAloneWeekdays;
}

}  // namespace text
}  // namespace como
