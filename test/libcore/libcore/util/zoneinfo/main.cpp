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
#include "ZoneInfoTestHelper.h"
#include "como/io/ByteBufferFactory.h"
#include "libcore/util/ZoneInfoDBFactory.h"
#include "libcore/util/ZoneInfoDB.h"
#include "libcore/util/ZoneInfoFactory.h"
#include "como.core.CSystem.h"
#include "como.core.ILong.h"
#include "como.core.ISystem.h"
#include "como.io.IBuffer.h"
#include "como.io.IByteBuffer.h"
#include "como.io.IIntegerBuffer.h"
#include "como.io.IShortBuffer.h"
#include "como.util.CDate.h"
#include "como.util.IDate.h"
#include "como.util.ITimeZone.h"
#include "libcore.io.IBufferIterator.h"
#include "libcore.util.CZoneInfoWallTime.h"
#include "libcore.util.IZoneInfo.h"
#include "libcore.util.IZoneInfoDBTzData.h"
#include "libcore.util.IZoneInfoWallTime.h"
#include <comoobj.h>
#include <stdio.h>
#include <unistd.h>
#include <gtest/gtest.h>

using como::core::CSystem;
using como::core::IID_ISystem;
using como::core::ILong;
using como::core::ISystem;
using como::io::ByteBufferFactory;
using como::io::IBuffer;
using como::io::IByteBuffer;
using como::io::IIntegerBuffer;
using como::io::IShortBuffer;
using como::util::CDate;
using como::util::IDate;
using como::util::IID_IDate;
using como::util::ITimeZone;
using libcore::io::IBufferIterator;
using libcore::io::IID_IBufferIterator;
using libcore::util::CZoneInfoWallTime;
using libcore::util::IID_IZoneInfoWallTime;
using libcore::util::IZoneInfo;
using libcore::util::IZoneInfoDBTzData;
using libcore::util::IZoneInfoWallTime;
using libcore::util::ZoneInfoDB;
using libcore::util::ZoneInfoDBFactory;
using libcore::util::ZoneInfoFactory;

class ByteBufferIterator
    : public Object
    , public IBufferIterator
{
public:
    ByteBufferIterator(
        /* [in] */ IByteBuffer* buffer)
        : mBuffer(buffer)
    {}

    COMO_INTERFACE_DECL();

    ECode Seek(
        /* [in] */ Integer offset) override
    {
        return IBuffer::Probe(mBuffer)->SetPosition(offset);
    }

    ECode Skip(
        /* [in] */ Integer byteCount) override
    {
        Integer pos;
        IBuffer::Probe(mBuffer)->GetPosition(pos);
        IBuffer::Probe(mBuffer)->SetPosition(pos + byteCount);
        return NOERROR;
    }

    ECode Pos(
        /* [out] */ Integer* offset) override
    {
        return IBuffer::Probe(mBuffer)->GetPosition(*offset);
    }

    ECode ReadByteArray(
        /* [out] */ Array<Byte>& dst,
        /* [in] */ Integer dstOffset,
        /* [in] */ Integer byteCount) override
    {
        return mBuffer->Get(dst, dstOffset, byteCount);
    }

    ECode ReadByte(
        /* [out] */ Byte* result) override
    {
        return mBuffer->Get(*result);
    }

    ECode ReadInteger(
        /* [out] */ Integer* result) override
    {
        AutoPtr<IIntegerBuffer> buffer;
        mBuffer->AsIntegerBuffer(buffer);
        FAIL_RETURN(buffer->Get(*result));

        Skip(4);
        return NOERROR;
    }

    ECode ReadIntegerArray(
        /* [out] */ Array<Integer>& dst,
        /* [in] */ Integer dstOffset,
        /* [in] */ Integer intCount) override
    {
        AutoPtr<IIntegerBuffer> buffer;
        mBuffer->AsIntegerBuffer(buffer);
        FAIL_RETURN(buffer->Get(dst, dstOffset, intCount));

        Skip(4 * intCount);
        return NOERROR;
    }

    ECode ReadShort(
        /* [out] */ Short* result) override
    {
        AutoPtr<IShortBuffer> buffer;
        mBuffer->AsShortBuffer(buffer);
        FAIL_RETURN(buffer->Get(*result));

        Skip(2);
        return NOERROR;
    }

private:
    AutoPtr<IByteBuffer> mBuffer;
};

COMO_INTERFACE_IMPL_1(ByteBufferIterator, Object, IBufferIterator);

static Integer SecondsInMillis(
    /* [in] */ Integer seconds)
{
    return seconds * 1000;
}

AutoPtr<IZoneInfo> CreateZoneInfo(
    /* [in] */ const String& name,
    /* [in] */ Long currentTimeMillis,
    /* [in] */ Array<Byte>& bytes)
{
    AutoPtr<IByteBuffer> bb;
    ByteBufferFactory::Wrap(bytes, &bb);
    AutoPtr<ByteBufferIterator> bufferIterator = new ByteBufferIterator(bb);
    AutoPtr<IZoneInfo> zoneInfo;
    ZoneInfoFactory::ReadTimeZone(
            String::Format("TimeZone for '%s'", name.string()),
            bufferIterator, currentTimeMillis, &zoneInfo);
    return zoneInfo;
}

AutoPtr<IZoneInfo> CreateZoneInfo(
    /* [in] */ const String& name,
    /* [in] */ Array<Array<Integer>>& transitions,
    /* [in] */ Array<Array<Integer>>& types,
    /* [in] */ Long currentTimeMillis)
{
    AutoPtr<ZoneInfoTestHelper::ZicDataBuilder> builder =
            new ZoneInfoTestHelper::ZicDataBuilder();
    builder->SetTransitionsAndTypes(transitions, types);
    Array<Byte> bytes = builder->Build();
    return CreateZoneInfo(name, currentTimeMillis, bytes);
}

AutoPtr<IZoneInfo> CreateZoneInfo(
    /* [in] */ Array<Array<Integer>>& transitions,
    /* [in] */ Array<Array<Integer>>& types)
{
    AutoPtr<ISystem> system;
    CSystem::New(IID_ISystem, (IInterface**)&system);
    Long millis;
    system->GetCurrentTimeMillis(millis);
    return CreateZoneInfo("ZoneInfoTest", transitions, types, millis);
}

AutoPtr<IZoneInfo> CreateZoneInfo(
    /* [in] */ Array<Array<Integer>>& transitions,
    /* [in] */ Array<Array<Integer>>& types,
    /* [in] */ Long currentTimeMillis)
{
    return CreateZoneInfo("ZoneInfoTest", transitions, types, currentTimeMillis);
}

TEST(ZoneInfoTest, TestMakeTimeZoneNoTypes)
{
    Array<Array<Integer>> transitions;
    Array<Array<Integer>> types;
    AutoPtr<IZoneInfo> zoneInfo = CreateZoneInfo(transitions, types);
    EXPECT_EQ(zoneInfo, nullptr);
}

TEST(ZoneInfoTest, TestMakeTimeZoneOneTypeNoTransitions)
{
    Array<Array<Integer>> transitions;
    Array<Array<Integer>> types{ {4800, 0} };
    AutoPtr<IZoneInfo> zoneInfo = CreateZoneInfo(transitions, types);
    EXPECT_NE(zoneInfo, nullptr);

    Integer offset;
    ITimeZone::Probe(zoneInfo)->GetOffset(ILong::MIN_VALUE, offset);
    EXPECT_EQ(SecondsInMillis(4800), offset);
    ITimeZone::Probe(zoneInfo)->GetOffset(0, offset);
    EXPECT_EQ(SecondsInMillis(4800), offset);
    ITimeZone::Probe(zoneInfo)->GetOffset(ILong::MAX_VALUE, offset);
    EXPECT_EQ(SecondsInMillis(4800), offset);

    Boolean useDaylightTime;
    ITimeZone::Probe(zoneInfo)->UseDaylightTime(useDaylightTime);
    EXPECT_FALSE(useDaylightTime);
    Integer savingTime;
    ITimeZone::Probe(zoneInfo)->GetDSTSavings(savingTime);
    EXPECT_EQ(0, savingTime);

    ITimeZone::Probe(zoneInfo)->GetRawOffset(offset);
    EXPECT_EQ(SecondsInMillis(4800), offset);
}

TEST(ZoneInfoTest, TestReadTimeZoneOneNonDstTransition)
{
    Array<Array<Integer>> transitions{ {0, 0} };
    Array<Array<Integer>> types{ {3600, 0} };
    AutoPtr<IZoneInfo> zoneInfo = CreateZoneInfo(transitions, types);
    EXPECT_NE(zoneInfo, nullptr);

    Integer offset;
    ITimeZone::Probe(zoneInfo)->GetOffset(SecondsInMillis(-2), offset);
    EXPECT_EQ(SecondsInMillis(3600), offset);
    ITimeZone::Probe(zoneInfo)->GetOffset(0, offset);
    EXPECT_EQ(SecondsInMillis(3600), offset);
    ITimeZone::Probe(zoneInfo)->GetOffset(SecondsInMillis(2), offset);
    EXPECT_EQ(SecondsInMillis(3600), offset);

    Boolean useDaylightTime;
    ITimeZone::Probe(zoneInfo)->UseDaylightTime(useDaylightTime);
    EXPECT_FALSE(useDaylightTime);
    Integer savingTime;
    ITimeZone::Probe(zoneInfo)->GetDSTSavings(savingTime);
    EXPECT_EQ(0, savingTime);

    ITimeZone::Probe(zoneInfo)->GetRawOffset(offset);
    EXPECT_EQ(SecondsInMillis(3600), offset);
}

TEST(ZoneInfoTest, TestReadTimeZoneOneDstTransition)
{
    Array<Array<Integer>> transitions{ {0, 0} };
    Array<Array<Integer>> types{ {3600, 1} };
    AutoPtr<IZoneInfo> zoneInfo = CreateZoneInfo(transitions, types);
    EXPECT_EQ(zoneInfo, nullptr);
}

TEST(ZoneInfoTest, TestReadTimeZoneNegativeTranstion)
{
    Array<Array<Integer>> transitions{
        {-2000, 0}, {-5, 1}, {0, 2} };
    Array<Array<Integer>> types{
        {1800, 0}, {3600, 1}, {5400, 0} };
    AutoPtr<IZoneInfo> zoneInfo = CreateZoneInfo(transitions, types);
    EXPECT_NE(zoneInfo, nullptr);

    Integer offset;
    ITimeZone::Probe(zoneInfo)->GetOffset(SecondsInMillis(-5) - 1, offset);
    EXPECT_EQ(SecondsInMillis(1800), offset);

    AutoPtr<IDate> date;
    CDate::New(SecondsInMillis(-5) - 1, IID_IDate, (IInterface**)&date);
    Boolean inDaylightTime;
    ITimeZone::Probe(zoneInfo)->InDaylightTime(date, inDaylightTime);
    EXPECT_FALSE(inDaylightTime);

    ITimeZone::Probe(zoneInfo)->GetOffset(SecondsInMillis(-5), offset);
    EXPECT_EQ(SecondsInMillis(3600), offset);
    date = nullptr;
    CDate::New(SecondsInMillis(-5), IID_IDate, (IInterface**)&date);
    ITimeZone::Probe(zoneInfo)->InDaylightTime(date, inDaylightTime);
    EXPECT_TRUE(inDaylightTime);

    ITimeZone::Probe(zoneInfo)->GetOffset(SecondsInMillis(-5) + 1, offset);
    EXPECT_EQ(SecondsInMillis(3600), offset);
    date = nullptr;
    CDate::New(SecondsInMillis(-5) + 1, IID_IDate, (IInterface**)&date);
    ITimeZone::Probe(zoneInfo)->InDaylightTime(date, inDaylightTime);
    EXPECT_TRUE(inDaylightTime);

    Boolean useDaylightTime;
    ITimeZone::Probe(zoneInfo)->UseDaylightTime(useDaylightTime);
    EXPECT_FALSE(useDaylightTime);
    Integer savingTime;
    ITimeZone::Probe(zoneInfo)->GetDSTSavings(savingTime);
    EXPECT_EQ(0, savingTime);

    ITimeZone::Probe(zoneInfo)->GetRawOffset(offset);
    EXPECT_EQ(SecondsInMillis(5400), offset);
}

TEST(ZoneInfoTest, TestReadTimeZonePositiveTranstion)
{
    Array<Array<Integer>> transitions{
        {0, 0}, {5, 1}, {2000, 2} };
    Array<Array<Integer>> types{
        {1800, 0}, {3600, 1}, {5400, 0} };
    AutoPtr<IZoneInfo> zoneInfo = CreateZoneInfo(transitions, types);
    EXPECT_NE(zoneInfo, nullptr);

    Integer offset;
    ITimeZone::Probe(zoneInfo)->GetOffset(SecondsInMillis(5) - 1, offset);
    EXPECT_EQ(SecondsInMillis(1800), offset);

    AutoPtr<IDate> date;
    CDate::New(SecondsInMillis(5) - 1, IID_IDate, (IInterface**)&date);
    Boolean inDaylightTime;
    ITimeZone::Probe(zoneInfo)->InDaylightTime(date, inDaylightTime);
    EXPECT_FALSE(inDaylightTime);

    ITimeZone::Probe(zoneInfo)->GetOffset(SecondsInMillis(5), offset);
    EXPECT_EQ(SecondsInMillis(3600), offset);
    date = nullptr;
    CDate::New(SecondsInMillis(5), IID_IDate, (IInterface**)&date);
    ITimeZone::Probe(zoneInfo)->InDaylightTime(date, inDaylightTime);
    EXPECT_TRUE(inDaylightTime);

    ITimeZone::Probe(zoneInfo)->GetOffset(SecondsInMillis(5) + 1, offset);
    EXPECT_EQ(SecondsInMillis(3600), offset);
    date = nullptr;
    CDate::New(SecondsInMillis(5) + 1, IID_IDate, (IInterface**)&date);
    ITimeZone::Probe(zoneInfo)->InDaylightTime(date, inDaylightTime);
    EXPECT_TRUE(inDaylightTime);

    Boolean useDaylightTime;
    ITimeZone::Probe(zoneInfo)->UseDaylightTime(useDaylightTime);
    EXPECT_FALSE(useDaylightTime);
    Integer savingTime;
    ITimeZone::Probe(zoneInfo)->GetDSTSavings(savingTime);
    EXPECT_EQ(0, savingTime);

    ITimeZone::Probe(zoneInfo)->GetRawOffset(offset);
    EXPECT_EQ(SecondsInMillis(5400), offset);
}

TEST(ZoneInfoTest, TestReadTimeZoneHasFutureDSTNoPastDSTNegativeTransitions)
{
    Array<Array<Integer>> transitions{
        {-2000, 0}, {-500, 1}, {-100, 2} };
    Array<Array<Integer>> types{
        {1800, 0}, {3600, 0}, {5400, 1} };
    Integer expectedDSTSavings = SecondsInMillis(5400 - 3600);

    AutoPtr<IZoneInfo> zoneInfo = CreateZoneInfo(transitions, types, SecondsInMillis(-700));
    EXPECT_NE(zoneInfo, nullptr);

    Boolean useDaylightTime;
    ITimeZone::Probe(zoneInfo)->UseDaylightTime(useDaylightTime);
    EXPECT_TRUE(useDaylightTime);
    Integer savingTime;
    ITimeZone::Probe(zoneInfo)->GetDSTSavings(savingTime);
    EXPECT_EQ(expectedDSTSavings, savingTime);

    zoneInfo = CreateZoneInfo(transitions, types, SecondsInMillis(-100) - 5);
    EXPECT_NE(zoneInfo, nullptr);

    ITimeZone::Probe(zoneInfo)->UseDaylightTime(useDaylightTime);
    EXPECT_TRUE(useDaylightTime);
    ITimeZone::Probe(zoneInfo)->GetDSTSavings(savingTime);
    EXPECT_EQ(expectedDSTSavings, savingTime);
}

TEST(ZoneInfoTest, TestReadTimeZoneHasFutureDSTNoPastDSTPositiveTransitions)
{
    Array<Array<Integer>> transitions{
        {4000, 0}, {5500, 1}, {6000, 2} };
    Array<Array<Integer>> types{
        {1800, 0}, {3600, 0}, {7200, 1} };
    Integer expectedDSTSavings = SecondsInMillis(7200 - 3600);

    AutoPtr<IZoneInfo> zoneInfo = CreateZoneInfo(transitions, types, SecondsInMillis(4500));
    EXPECT_NE(zoneInfo, nullptr);

    Boolean useDaylightTime;
    ITimeZone::Probe(zoneInfo)->UseDaylightTime(useDaylightTime);
    EXPECT_TRUE(useDaylightTime);
    Integer savingTime;
    ITimeZone::Probe(zoneInfo)->GetDSTSavings(savingTime);
    EXPECT_EQ(expectedDSTSavings, savingTime);

    zoneInfo = CreateZoneInfo(transitions, types, SecondsInMillis(6000) - 5);
    EXPECT_NE(zoneInfo, nullptr);

    ITimeZone::Probe(zoneInfo)->UseDaylightTime(useDaylightTime);
    EXPECT_TRUE(useDaylightTime);
    ITimeZone::Probe(zoneInfo)->GetDSTSavings(savingTime);
    EXPECT_EQ(expectedDSTSavings, savingTime);
}

TEST(ZoneInfoTest, TestReadTimeZoneHasPastDSTNoFutureDSTNegativeTransitions)
{
    Array<Array<Integer>> transitions{
        {-5000, 0}, {-2000, 1}, {-500, 0}, {0, 2} };
    Array<Array<Integer>> types{
        {3600, 0}, {1800, 1}, {5400, 0} };
    AutoPtr<IZoneInfo> zoneInfo = CreateZoneInfo(transitions, types, SecondsInMillis(-1));
    EXPECT_NE(zoneInfo, nullptr);

    Boolean useDaylightTime;
    ITimeZone::Probe(zoneInfo)->UseDaylightTime(useDaylightTime);
    EXPECT_FALSE(useDaylightTime);
    Integer savingTime;
    ITimeZone::Probe(zoneInfo)->GetDSTSavings(savingTime);
    EXPECT_EQ(0, savingTime);

    zoneInfo = CreateZoneInfo(transitions, types, SecondsInMillis(-2000) + 5);
    EXPECT_NE(zoneInfo, nullptr);

    ITimeZone::Probe(zoneInfo)->UseDaylightTime(useDaylightTime);
    EXPECT_FALSE(useDaylightTime);
    ITimeZone::Probe(zoneInfo)->GetDSTSavings(savingTime);
    EXPECT_EQ(0, savingTime);
}

TEST(ZoneInfoTest, TestReadTimeZoneHasPastDSTNoFutureDSTPositiveTransitions)
{
    Array<Array<Integer>> transitions{
        {1000, 0}, {4000, 1}, {5500, 0}, {6000, 2} };
    Array<Array<Integer>> types{
        {3600, 0}, {1800, 1}, {5400, 0} };
    AutoPtr<IZoneInfo> zoneInfo = CreateZoneInfo(transitions, types, SecondsInMillis(4700));
    EXPECT_NE(zoneInfo, nullptr);

    Boolean useDaylightTime;
    ITimeZone::Probe(zoneInfo)->UseDaylightTime(useDaylightTime);
    EXPECT_FALSE(useDaylightTime);
    Integer savingTime;
    ITimeZone::Probe(zoneInfo)->GetDSTSavings(savingTime);
    EXPECT_EQ(0, savingTime);

    zoneInfo = CreateZoneInfo(transitions, types, SecondsInMillis(4000) + 5);
    EXPECT_NE(zoneInfo, nullptr);

    ITimeZone::Probe(zoneInfo)->UseDaylightTime(useDaylightTime);
    EXPECT_FALSE(useDaylightTime);
    ITimeZone::Probe(zoneInfo)->GetDSTSavings(savingTime);
    EXPECT_EQ(0, savingTime);
}

TEST(ZoneInfoTest, TestReadTimeZoneLotsOfTypes)
{
    Array<Array<Integer>> transitions{ {-2000, 255} };
    Array<Array<Integer>> types(256);
    for (Integer i = 0; i < types.GetLength(); i++) {
        types[i] = Array<Integer>(2);
    }
    types[255] = {3600, 0};
    AutoPtr<IZoneInfo> zoneInfo = CreateZoneInfo(transitions, types, IInteger::MIN_VALUE);
    EXPECT_NE(zoneInfo, nullptr);

    Boolean useDaylightTime;
    ITimeZone::Probe(zoneInfo)->UseDaylightTime(useDaylightTime);
    EXPECT_FALSE(useDaylightTime);
    Integer savingTime;
    ITimeZone::Probe(zoneInfo)->GetDSTSavings(savingTime);
    EXPECT_EQ(0, savingTime);

    AutoPtr<IZoneInfoWallTime> wallTime;
    CZoneInfoWallTime::New(IID_IZoneInfoWallTime, (IInterface**)&wallTime);
    // ECode ec = wallTime->Localtime(0, zoneInfo);
    // EXPECT_EQ(ec, NOERROR);
    // Integer time;
    // ec = wallTime->Mktime(zoneInfo, &time);
    // EXPECT_EQ(ec, NOERROR);
    // EXPECT_NE(time, -1);
}

/*
 * Android relies on the tzdata file shipped on the device here. A host build
 * has no such file, and ZoneInfoDB then reports the emergency fallback, a
 * database holding the single hard-coded "GMT" zone that TimeZone handles on
 * its own and which carries no zone data to read. Assert that fallback
 * contract instead of walking a database that has nothing in it.
 */
TEST(ZoneInfoTest, TestReadTimeZoneAll)
{
    AutoPtr<IZoneInfoDBTzData> instance;
    ZoneInfoDBFactory::GetInstance(&instance);

    String version;
    instance->GetVersion(&version);
    Array<String> availableIDs;
    Array<String>* availableIDsHeld = nullptr;
    instance->GetAvailableIDs(&availableIDsHeld);
    if (nullptr != availableIDsHeld) { availableIDs = *availableIDsHeld; delete availableIDsHeld; }
    if (version.Equals("missing")) {
        ASSERT_EQ(1, availableIDs.GetLength());
        EXPECT_STREQ("GMT", availableIDs[0].string());
        return;
    }

    for (String id : availableIDs) {
        AutoPtr<IBufferIterator> bufferIterator;
        instance->GetBufferIterator(id, &bufferIterator);
        ASSERT_NE(bufferIterator, nullptr);

        AutoPtr<IZoneInfo> zoneInfo;
        ZoneInfoFactory::ReadTimeZone(id, bufferIterator, ILong::MIN_VALUE, &zoneInfo);
        EXPECT_NE(zoneInfo, nullptr);
        String zID;
        ITimeZone::Probe(zoneInfo)->GetID(zID);
        EXPECT_STREQ(id.string(), zID.string());
    }
}

TEST(ZoneInfoTest, TestReadTimeZoneValid)
{
    AutoPtr<ZoneInfoTestHelper::ZicDataBuilder> builder =
            new ZoneInfoTestHelper::ZicDataBuilder();
    builder->InitializeToValid();
    AutoPtr<ISystem> system;
    CSystem::New(IID_ISystem, (IInterface**)&system);
    Long millis;
    system->GetCurrentTimeMillis(millis);
    Array<Byte> bytes = builder->Build();
    AutoPtr<IZoneInfo> zoneInfo = CreateZoneInfo(String("ZoneInfoTest"),
            millis, bytes);
    EXPECT_NE(zoneInfo, nullptr);
}

TEST(ZoneInfoTest, TestReadTimeZoneBadMagic)
{
    AutoPtr<ZoneInfoTestHelper::ZicDataBuilder> builder =
            new ZoneInfoTestHelper::ZicDataBuilder();
    builder->InitializeToValid();
    builder->SetMagic(0xdeadbeef);
    AutoPtr<ISystem> system;
    CSystem::New(IID_ISystem, (IInterface**)&system);
    Long millis;
    system->GetCurrentTimeMillis(millis);
    Array<Byte> bytes = builder->Build();
    AutoPtr<IZoneInfo> zoneInfo = CreateZoneInfo(String("ZoneInfoTest"),
            millis, bytes);
    EXPECT_EQ(zoneInfo, nullptr);
}

TEST(ZoneInfoTest, TestReadTimeZoneTooManyTypes)
{
    AutoPtr<ZoneInfoTestHelper::ZicDataBuilder> builder =
            new ZoneInfoTestHelper::ZicDataBuilder();
    builder->InitializeToValid();
    builder->SetTypeCountOverride(257);
    AutoPtr<ISystem> system;
    CSystem::New(IID_ISystem, (IInterface**)&system);
    Long millis;
    system->GetCurrentTimeMillis(millis);
    Array<Byte> bytes = builder->Build();
    AutoPtr<IZoneInfo> zoneInfo = CreateZoneInfo(String("ZoneInfoTest"),
            millis, bytes);
    EXPECT_EQ(zoneInfo, nullptr);
}

TEST(ZoneInfoTest, TestReadTimeZoneTooManyTransitions)
{
    AutoPtr<ZoneInfoTestHelper::ZicDataBuilder> builder =
            new ZoneInfoTestHelper::ZicDataBuilder();
    builder->InitializeToValid();
    builder->SetTransitionCountOverride(2001);
    AutoPtr<ISystem> system;
    CSystem::New(IID_ISystem, (IInterface**)&system);
    Long millis;
    system->GetCurrentTimeMillis(millis);
    Array<Byte> bytes = builder->Build();
    AutoPtr<IZoneInfo> zoneInfo = CreateZoneInfo(String("ZoneInfoTest"),
            millis, bytes);
    EXPECT_EQ(zoneInfo, nullptr);
}

TEST(ZoneInfoTest, TestReadTimeZoneNegativeTypes)
{
    AutoPtr<ZoneInfoTestHelper::ZicDataBuilder> builder =
            new ZoneInfoTestHelper::ZicDataBuilder();
    builder->InitializeToValid();
    builder->SetTypeCountOverride(-1);
    AutoPtr<ISystem> system;
    CSystem::New(IID_ISystem, (IInterface**)&system);
    Long millis;
    system->GetCurrentTimeMillis(millis);
    Array<Byte> bytes = builder->Build();
    AutoPtr<IZoneInfo> zoneInfo = CreateZoneInfo(String("ZoneInfoTest"),
            millis, bytes);
    EXPECT_EQ(zoneInfo, nullptr);
}

TEST(ZoneInfoTest, TestReadTimeZoneNegativeTransitions)
{
    AutoPtr<ZoneInfoTestHelper::ZicDataBuilder> builder =
            new ZoneInfoTestHelper::ZicDataBuilder();
    builder->InitializeToValid();
    builder->SetTransitionCountOverride(-1);
    AutoPtr<ISystem> system;
    CSystem::New(IID_ISystem, (IInterface**)&system);
    Long millis;
    system->GetCurrentTimeMillis(millis);
    Array<Byte> bytes = builder->Build();
    AutoPtr<IZoneInfo> zoneInfo = CreateZoneInfo(String("ZoneInfoTest"),
            millis, bytes);
    EXPECT_EQ(zoneInfo, nullptr);
}

TEST(ZoneInfoTest, TestReadTimeZoneTransitionsNotSorted)
{
    Array<Array<Integer>> transitions{
        {1000, 0}, {3000, 1}, {2000, 0} };
    Array<Array<Integer>> types{
        {3600, 0}, {1800, 1} };

    AutoPtr<ZoneInfoTestHelper::ZicDataBuilder> builder =
            new ZoneInfoTestHelper::ZicDataBuilder();
    builder->InitializeToValid();
    builder->SetTransitionsAndTypes(transitions, types);
    AutoPtr<ISystem> system;
    CSystem::New(IID_ISystem, (IInterface**)&system);
    Long millis;
    system->GetCurrentTimeMillis(millis);
    Array<Byte> bytes = builder->Build();
    AutoPtr<IZoneInfo> zoneInfo = CreateZoneInfo(String("ZoneInfoTest"),
            millis, bytes);
    EXPECT_EQ(zoneInfo, nullptr);
}

TEST(ZoneInfoTest, TestReadTimeZoneInvalidTypeIndex)
{
    Array<Array<Integer>> transitions{
        {1000, 0}, {2000, 2}, {3000, 0} };
    Array<Array<Integer>> types{
        {3600, 0}, {1800, 1} };

    AutoPtr<ZoneInfoTestHelper::ZicDataBuilder> builder =
            new ZoneInfoTestHelper::ZicDataBuilder();
    builder->InitializeToValid();
    builder->SetTransitionsAndTypes(transitions, types);
    AutoPtr<ISystem> system;
    CSystem::New(IID_ISystem, (IInterface**)&system);
    Long millis;
    system->GetCurrentTimeMillis(millis);
    Array<Byte> bytes = builder->Build();
    AutoPtr<IZoneInfo> zoneInfo = CreateZoneInfo(String("ZoneInfoTest"),
            millis, bytes);
    EXPECT_EQ(zoneInfo, nullptr);
}

TEST(ZoneInfoTest, TestReadTimeZoneInvalidIsDst)
{
    Array<Array<Integer>> transitions{
        {1000, 0}, {2000, 1}, {3000, 0} };
    Array<Array<Integer>> types{
        {3600, 0}, {1800, 2} };

    AutoPtr<ZoneInfoTestHelper::ZicDataBuilder> builder =
            new ZoneInfoTestHelper::ZicDataBuilder();
    builder->InitializeToValid();
    builder->SetTransitionsAndTypes(transitions, types);
    AutoPtr<ISystem> system;
    CSystem::New(IID_ISystem, (IInterface**)&system);
    Long millis;
    system->GetCurrentTimeMillis(millis);
    Array<Byte> bytes = builder->Build();
    AutoPtr<IZoneInfo> zoneInfo = CreateZoneInfo(String("ZoneInfoTest"),
            millis, bytes);
    EXPECT_EQ(zoneInfo, nullptr);
}

/**
 * A blob that stops in the middle of a field is not a zone: every field of it
 * is read before the one after it is known to be there, and a read that ran
 * off the end must not be taken as a value. Android answers null for such a
 * file (its reader throws and the database falls back), and a truncated or
 * partly written tzdata on a device is exactly this.
 */
TEST(ZoneInfoTest, ABlobThatStopsInTheMiddleIsNoZone)
{
    AutoPtr<ZoneInfoTestHelper::ZicDataBuilder> builder =
            new ZoneInfoTestHelper::ZicDataBuilder();
    builder->InitializeToValid();
    Array<Byte> whole = builder->Build();
    ASSERT_FALSE(whole.IsNull());
    ASSERT_GT(whole.GetLength(), 44) << "the whole blob has a header and a type";

    // The last byte of a type is the abbreviation index, which is skipped
    // rather than read (java skips it too, and a skip does not look), so a
    // blob missing only that one is still a zone. Everything shorter than
    // that stops in the middle of a field that is read.
    Integer theOnlyOneThatMayBeTaken = whole.GetLength() - 1;

    for (Integer length = 0;  length < whole.GetLength();  length++) {
        Array<Byte> cut(length);
        for (Integer i = 0;  i < length;  i++) {
            cut[i] = whole[i];
        }
        AutoPtr<IZoneInfo> zoneInfo = CreateZoneInfo(String("CutTo ") +
                String::Format("%d", length), 0, cut);
        if (zoneInfo != nullptr) {
            Integer raw = -1;
            ITimeZone::Probe(zoneInfo)->GetRawOffset(raw);
            EXPECT_EQ(theOnlyOneThatMayBeTaken, length)
                    << "a blob cut to " << length << " of " << whole.GetLength()
                    << " bytes was taken for a zone, and it answers a raw "
                    << "offset of " << raw << " ms, which is nowhere in the file";
        }
        else {
            EXPECT_NE(theOnlyOneThatMayBeTaken, length)
                    << "a blob missing only the byte that is skipped was refused";
        }
    }
}

/**
 * A tzdata file whose header is fine but whose zone blob is not is loaded all
 * the same (the header is the only thing a load looks at), and every question
 * asked of it afterwards must come back as an answer, not as a dereference of
 * the zone that could not be built. Android's create says IllegalStateException
 * in this situation; answering that a zone that cannot be built matches no
 * offset and is not a zone is how that is said here.
 *
 * The layout of the file the builder writes is fixed: the header is 12 bytes
 * and three ints, so the index stands at 24, an entry is 40 bytes of id and
 * three ints, and the zone blob stands at 76. The first four bytes of the blob
 * are its "TZif" magic, which is what a corrupt blob is made of here.
 */
TEST(ZoneInfoTest, AFileWhoseZoneBlobIsCorruptIsNotADereference)
{
    AutoPtr<ZoneInfoTestHelper::TzDataBuilder> builder =
            new ZoneInfoTestHelper::TzDataBuilder();
    builder->InitializeToValid();
    Array<Byte> good = builder->Build();
    ASSERT_GT(good.GetLength(), 80) << "the layout this attack relies on";

    // The data offset is the second int of the header (the first stands at
    // 12, right behind the 12 bytes of magic), and the first four bytes of
    // what stands there are the magic of the zone blob.
    Integer dataOffset = ((good[16] & 0xff) << 24) | ((good[17] & 0xff) << 16)
            | ((good[18] & 0xff) << 8) | (good[19] & 0xff);
    ASSERT_EQ(76, dataOffset) << "one zone, so the blob is right behind the index";
    ASSERT_EQ(0x54, good[dataOffset]) << "the blob starts with \"TZif\"";

    char path[128];
    snprintf(path, sizeof(path), "/tmp/como_tzdata_%d_good", (int)getpid());
    FILE* f = fopen(path, "wb");
    ASSERT_NE(nullptr, f);
    fwrite(good.GetPayload(), 1, good.GetLength(), f);
    fclose(f);

    AutoPtr<IZoneInfoDBTzData> goodDb = ZoneInfoDB::TzData::LoadTzData(String(path));
    ASSERT_NE(nullptr, goodDb.Get()) << "a good file is loaded";
    unlink(path);

    // The control: the good file answers its zone and its offset.
    Array<String>* idsHeld = nullptr;
    EXPECT_EQ(NOERROR, goodDb->GetAvailableIDs(3600000, &idsHeld));
    ASSERT_NE(nullptr, idsHeld);
    EXPECT_EQ(1, idsHeld->GetLength())
            << "the zone whose raw offset is an hour east is the one it has";
    delete idsHeld;
    goodDb->Close();

    // The attack: the same file with the magic of its zone blob taken out.
    Array<Byte> evil = good;
    for (Integer i = 0;  i < 4;  i++) {
        evil[dataOffset + i] = 0;
    }
    snprintf(path, sizeof(path), "/tmp/como_tzdata_%d_evil", (int)getpid());
    f = fopen(path, "wb");
    ASSERT_NE(nullptr, f);
    fwrite(evil.GetPayload(), 1, evil.GetLength(), f);
    fclose(f);

    AutoPtr<IZoneInfoDBTzData> evilDb = ZoneInfoDB::TzData::LoadTzData(String(path));
    ASSERT_NE(nullptr, evilDb.Get()) << "the header is fine, so the file is loaded";
    unlink(path);

    // None of these may dereference the zone that could not be built: the
    // failure is answered, and out of it comes no zone and no id.
    AutoPtr<IZoneInfo> zone;
    ECode made = evilDb->MakeTimeZone(String("Europe/Elbonia"), (IZoneInfo**)&zone);
    EXPECT_TRUE(FAILED(made) || nullptr == zone.Get())
            << "a zone that cannot be built is not a zone";

    Array<String>* evilIdsHeld = nullptr;
    ECode asked = evilDb->GetAvailableIDs(3600000, &evilIdsHeld);
    EXPECT_TRUE(FAILED(asked) || nullptr == evilIdsHeld
            || 0 == evilIdsHeld->GetLength())
            << "a zone that cannot be built matches no offset";
    if (nullptr != evilIdsHeld) {
        delete evilIdsHeld;
    }

    Boolean has = true;
    ECode wanted = evilDb->HasTimeZone(String("Europe/Elbonia"), &has);
    EXPECT_TRUE(FAILED(wanted) || !has);

    evilDb->Close();
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
