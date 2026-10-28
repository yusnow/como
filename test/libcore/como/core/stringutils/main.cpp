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

#include <como/core/Math.h>
#include <como/core/StringUtils.h>
#include <como.core.IDouble.h>
#include <como.core.IFloat.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::E_NUMBER_FORMAT_EXCEPTION;
using como::core::IDouble;
using como::core::IFloat;
using como::core::Math;
using como::core::StringUtils;

Byte ParseByte(const char* s, Integer radix = 10)
{
    Byte value = 0;
    StringUtils::ParseByte(String(s), radix, value);
    return value;
}

/**
 * Return the String itself: the bytes live in the String, and a pointer into
 * a String that has been destroyed points into freed memory.
 */
String ByteToString(Byte b)
{
    return StringUtils::ToString(b);
}

Short ParseShort(const char* s, Integer radix = 10)
{
    Short value = 0;
    StringUtils::ParseShort(String(s), radix, value);
    return value;
}

String ShortToString(Short s)
{
    return StringUtils::ToString(s);
}

Float ParseFloat(const char* s)
{
    Float value = 0;
    StringUtils::ParseFloat(String(s), value);
    return value;
}

String FloatToString(Float f)
{
    return StringUtils::ToString(f);
}

Double ParseDouble(const char* s)
{
    Double value = 0;
    StringUtils::ParseDouble(String(s), value);
    return value;
}

String DoubleToString(Double d)
{
    return StringUtils::ToString(d);
}

TEST(StringTest, ParseByteTest)
{
    EXPECT_EQ(119, ParseByte("119"));
    EXPECT_EQ(119, ParseByte("77", 16));
}

TEST(StringTest, ByteToStringTest)
{
    EXPECT_STREQ("119", ByteToString(119).string());
}

TEST(StringTest, ParseShortTest)
{
    EXPECT_EQ(12345, ParseShort("12345"));
    EXPECT_EQ(12345, ParseShort("3039", 16));
}

TEST(StringTest, ShortToStringTest)
{
    EXPECT_STREQ("12345", ShortToString(12345).string());
}

TEST(StringTest, ParseFloatTest)
{
    EXPECT_FLOAT_EQ(0.01234, ParseFloat("0.01234"));
}

TEST(StringTest, ParseDoubleTest)
{
    EXPECT_DOUBLE_EQ(0.056789e-23, ParseDouble("0.056789e-23"));
}

TEST(StringTest, DoubleToStringTest)
{
    EXPECT_STREQ("5.6789E-25", DoubleToString(0.056789e-23).string());
}

TEST(StringTest, StringEndsWithTest)
{
    EXPECT_TRUE(String("HelloWorld").EndsWith("World"));
}

TEST(StringTest, ToLowerCaseTest)
{
    EXPECT_STREQ("helloworld:)", String("HellOWoRlD:)").ToLowerCase().string());
}

TEST(StringTest, ToUpperCaseTest)
{
    EXPECT_STREQ("HELLOWORLD:)", String("HellOWoRlD:)").ToUpperCase().string());
}

static Long ParseDoubleBits(
    /* [in] */ const char* input)
{
    Double value = 0;
    ECode ec = StringUtils::ParseDouble(String(input), value);
    EXPECT_EQ(NOERROR, ec) << "parseDouble: " << input;
    return Math::DoubleToRawLongBits(value);
}

static Integer ParseFloatBits(
    /* [in] */ const char* input)
{
    Float value = 0;
    ECode ec = StringUtils::ParseFloat(String(input), value);
    EXPECT_EQ(NOERROR, ec) << "parseFloat: " << input;
    return Math::FloatToRawIntegerBits(value);
}

struct ParseDoubleCase {
    const char* input;
    unsigned long long bits;
};

static const ParseDoubleCase kParseDoubleCases[] = {
    { "0", 0x0ULL },
    { "-0", 0x8000000000000000ULL },
    { "0.0", 0x0ULL },
    { "-0.0", 0x8000000000000000ULL },
    { "1", 0x3FF0000000000000ULL },
    { "-1", 0xBFF0000000000000ULL },
    { "1.0", 0x3FF0000000000000ULL },
    { "1.5", 0x3FF8000000000000ULL },
    { "-1.5", 0xBFF8000000000000ULL },
    { "0.1", 0x3FB999999999999AULL },
    { "0.2", 0x3FC999999999999AULL },
    { "0.5", 0x3FE0000000000000ULL },
    { "1e0", 0x3FF0000000000000ULL },
    { "1E0", 0x3FF0000000000000ULL },
    { "1e1", 0x4024000000000000ULL },
    { "1e-1", 0x3FB999999999999AULL },
    { "1e10", 0x4202A05F20000000ULL },
    { "1e-10", 0x3DDB7CDFD9D7BDBBULL },
    { "1e308", 0x7FE1CCF385EBC8A0ULL },
    { "1e309", 0x7FF0000000000000ULL },
    { "-1e309", 0xFFF0000000000000ULL },
    { "1e-320", 0x7E8ULL },
    { "1e-400", 0x0ULL },
    { "-1e-400", 0x8000000000000000ULL },
    { "4.9e-324", 0x1ULL },
    { "2.5e-324", 0x1ULL },
    { "2.2250738585072011e-308", 0xFFFFFFFFFFFFFULL },
    { "2.2250738585072012e-308", 0x10000000000000ULL },
    { "2.2250738585072013e-308", 0x10000000000000ULL },
    { "2.2250738585072014e-308", 0x10000000000000ULL },
    { "1.7976931348623157e308", 0x7FEFFFFFFFFFFFFFULL },
    { "1.7976931348623158e308", 0x7FEFFFFFFFFFFFFFULL },
    { "0.000000000000000000000000001", 0x3A53CE9A36F23C10ULL },
    { "123456789012345678901234567890", 0x45F8EE90FF6C373EULL },
    { "12345.6789", 0x40C81CD6E631F8A1ULL },
    { "0.30000000000000004", 0x3FD3333333333334ULL },
    { "9007199254740993", 0x4340000000000000ULL },
    { "18014398509481985", 0x4350000000000000ULL },
    { "1.0000000000000002", 0x3FF0000000000001ULL },
    { "1.0000000000000001", 0x3FF0000000000000ULL },
    { "5e-324", 0x1ULL },
    { "3e-324", 0x1ULL },
    { "2e-324", 0x0ULL },
    { "1e-323", 0x2ULL },
    { "8.98846567431158e307", 0x7FE0000000000000ULL },
    { "1.7e308", 0x7FEE42D130773B76ULL },
    { "1.7976931348623157e+308", 0x7FEFFFFFFFFFFFFFULL },
    { "-1.7976931348623157e308", 0xFFEFFFFFFFFFFFFFULL },
    { "0.0000", 0x0ULL },
    { "000.000", 0x0ULL },
    { "00012.5", 0x4029000000000000ULL },
    { "1.", 0x3FF0000000000000ULL },
    { ".5", 0x3FE0000000000000ULL },
    { "-.5", 0xBFE0000000000000ULL },
    { "+.5", 0x3FE0000000000000ULL },
    { "+1.5", 0x3FF8000000000000ULL },
    { "007", 0x401C000000000000ULL },
    { "0e0", 0x0ULL },
    { "0e100", 0x0ULL },
    { "0e-100", 0x0ULL },
    { "-0e0", 0x8000000000000000ULL },
    { "1e0000000000000000000", 0x3FF0000000000000ULL },
    { "1e-1000000000000", 0x0ULL },
    { "1e1000000000000", 0x7FF0000000000000ULL },
    { "+89526.52675e-179", 0x1BCC57B29537F0ABULL },
    { "372004541.572e294", 0x7EC15BE1DE4FD312ULL },
    { "8.0e254", 0x74DB4781EAD1989EULL },
    { "-82.88e230", 0xF0155A8BD8EADF4CULL },
    { "15431074602.66928338e86", 0x53E71E2BBFF8C5A3ULL },
    { "+57372245442327982488e96", 0x57F74C147B3D3EA5ULL },
    { "-9737976386904005954e-328", 0x8000B342A6201E93ULL },
    { "6.0096e77", 0x5014C28D398CAF3CULL },
    { "+41362e-146", 0x22942CDEDBCF3B6EULL },
    { "+451554255e-200", 0x18349A15C613084BULL },
    { "0763.85e-64", 0x333F6C4786B318CEULL },
    { "+4.0234e-251", 0xBF26FA5BA75D5A8ULL },
    { "031.03575e293", 0x7D137011C7C253FBULL },
    { "99.3149071e44", 0x497BD57EC0FE743DULL },
    { "-1336.3e-184", 0x9A61BE764ACA9B54ULL },
    { "758941281917.9e-221", 0x1483F5EE8FEF0AD6ULL },
    { "4815057425228.161158e-47", 0x38D00032A5E40933ULL },
    { "733389.0e158", 0x61F4607845A83A1EULL },
    { "0.613649904800974e239", 0x7182D8F6BA577E97ULL },
    { "-3.9e294", 0xFD186D015A3DDB75ULL },
    { "+5861418.0e234", 0x71EC210DFCBC2472ULL },
    { "680704263223537966.38e-106", 0x2DA1552E584EEDB1ULL },
    { "295111721e-273", 0x903080F44276E6AULL },
    { "-64403064038559393381e-241", 0x92029FBF7B9F925BULL },
    { "045473656148.6322e-237", 0x10F13C6AC844E0F4ULL },
    { "88.752e-16", 0x3D03FC345811F337ULL },
    { "+2.147e-234", 0xF6B4E585F98B94EULL },
    { "+3753.339855e45", 0x4A048B8CA3D55F75ULL },
    { "42.517599839e-235", 0xF7B0994CF012C1FULL },
    { "+017.00174e148", 0x5EEA97C77CD51153ULL },
    { "-65692.9346e-309", 0x80C710C970C4DFA3ULL },
    { "+3214859872e10", 0x43FBE26C4348C2D8ULL },
    { "2728474221072753408e-148", 0x2508356093E3C753ULL },
    { "14560902799461e125", 0x5C9F4D474B8B1473ULL },
    { "028377966.26500e160", 0x62B33FEB74C70F7DULL },
    { "9e287", 0x7BB7A462C2DA658CULL },
    { "2e-20", 0x3BD79CA10C924223ULL },
    { "255620104247536106e127", 0x5DEA33E830E155A1ULL },
    { "+792.4e-227", 0x116776E92BA0E5C8ULL },
    { "4.613e140", 0x5D235E547AB6E2CDULL },
    { "60398343306249847e282", 0x7DF716919BAF2EB0ULL },
    { "+9.8e-214", 0x13B51D56D6FAF8CBULL },
    { "-0.69e-303", 0x80FE488D388C1DA2ULL },
    { "829266086719138e-106", 0x2D059F5149D7C712ULL },
    { "+30156003.4783614e45", 0x4AD42664CAEA4B6CULL },
    { "+312077081.9361e-247", 0xE6A02FD88071338ULL },
    { "9.65e-313", 0x2D79DED2EAULL },
    { "+7557952811201738.1301e60", 0x4FB0B5A6528A0596ULL },
    { "+4.8e-67", 0x3229E1AD2EA3D2D4ULL },
    { "+7490775826241e-120", 0x29B197A7EB85772FULL },
    { "+44630.32690145e-290", 0x4B0FD5D9176E311ULL },
    { "-754777e-58", 0xB51CEAD4CE7E1F6FULL },
    { "+106.23e220", 0x6E0782AAC94FC475ULL },
    { "22.48614903e-223", 0x11EA029552F0C8BCULL },
    { "4540043347258861402e178", 0x68C36F7468F8479DULL },
    { "-80235e45", 0xCA4B7312EAA3C865ULL },
    { "032220e-281", 0x686D898265448A3ULL },
    { "60.308e17", 0x43D4EC6D296FDB40ULL },
    { "0378.3828034353819621e-24", 0x3B7C96FCE3E41229ULL },
    { "-608e36", 0xC7FC9688A65FD70DULL },
    { "+50647815882.92e-319", 0x3A458188B1E20ULL },
    { "48.81499369e-244", 0xDA0AA61AED05383ULL },
    { "1968.4e10", 0x42B1E709D3E80000ULL },
    { "1564e-138", 0x23F2303BC8CB1B7EULL },
    { "+091258e-30", 0x3ABC3E3422B75701ULL },
    { "+466908403377e-223", 0x140F6FD3836E0FA2ULL },
    { "+9541603859579e-143", 0x24F0EE8125F89E63ULL },
    { "+7e6", 0x415AB3F000000000ULL },
    { "779728917301172e178", 0x67FB582258C5F422ULL },
    { "37633337494.446838e-61", 0x3576874ACCF39FB7ULL },
    { "+30630.85293645e-25", 0x3BACEE15F6E14254ULL },
    { "-8429121935259776e45", 0xCC94FB58ACF68165ULL },
    { "-00e-77", 0x8000000000000000ULL },
    { "528670020.96e-297", 0x4149BB466A75F60ULL },
    { "6577.782748e-272", 0x84160022E1314F8ULL },
    { "+609068e-208", 0x15F31894BD5413C2ULL },
    { "-573580275187e-32", 0xBBBB1628F8932E05ULL },
    { "843658949420050e-252", 0xEB5F987B16ED257ULL },
    { "-588439.218330e2", 0xC18C0F188EA9FBE7ULL },
    { "63.481372153674e-283", 0x58D7FD47468E0A1ULL },
    { "+700760959.001e29", 0x47CA5C152391A0B7ULL },
    { "+17154.34917147e212", 0x6CD3E79F8A999ECAULL },
    { "1e-304", 0xD18E3B9B374169ULL },
    { "0834.46751e125", 0x5A7ED188153059D7ULL },
    { "+79980503380672594271e43", 0x4CFF1B84B0100B67ULL },
    { "175957194984e286", 0x7DA5861F5F21ED8EULL },
    { "74e-125", 0x265F4EBF92DAAFF1ULL },
    { "5e-135", 0x240D12D41AFCA3C3ULL },
    { "41e175", 0x6499E6CE6DD8518EULL },
    { "1823494989560629e111", 0x5A258CEA6402D3E2ULL },
    { "-11064057600485.37e269", 0xFA7E79DD74994B1AULL },
    { "-9.257268664e110", 0xD6F8A2BB85E6A526ULL },
    { "+503877.660555105e-104", 0x2B860AC96579C515ULL },
    { "918590.9682e-244", 0xE8324246B9DCEF3ULL },
    { "-9559012587.88e-230", 0x924146D358A011D1ULL },
    { "+813.7e295", 0x7DC8E247CB66ED7AULL },
    { "+5314150011507078108.3e144", 0x61B79FC816D347B4ULL },
    { "762385161424.27918898e-91", 0x2F8214518CB23DD7ULL },
    { "-2908234.6849572487270e-303", 0x825E6E7F09B0E725ULL },
    { "7950501785076.83e-277", 0x919A2D2A527A4EEULL },
    { "1468.25e243", 0x730AE107E0AA8319ULL },
    { "+97.05289e214", 0x6CC685D371FFBE26ULL },
    { "-607270012.2e-88", 0xAF7CCD474C8C0C59ULL },
    { "14e-308", 0x392AEEA45AAEE0ULL },
    { "589096.84554099114e-286", 0x5C11BFC1F256757ULL },
    { "+5.9982339137501e238", 0x71826C3FE7F24B13ULL },
    { "7.317979719e-291", 0x3B241C41BE13AFDULL },
    { "-15601231801776e209", 0xEE1143972F216E34ULL },
    { "46e200", 0x69CE0C33B6459D62ULL },
    { "157640.96174e144", 0x5EE8A834C274B451ULL },
    { "1430e93", 0x53E56C60BB27BDB3ULL },
    { "+80289.929730517490e84", 0x52642E3684D3AE02ULL },
    { "528193742951089464e291", 0x7FF0000000000000ULL },
    { "+11.8634739e-21", 0x3BCC0307AB1103F6ULL },
    { "+129.2264e-119", 0x27AA11E5A9311ABAULL },
    { "86028e41", 0x49781C34D00CD738ULL },
    { "63144e37", 0x489CFE8AA1A2305DULL },
    { "-3309163e-100", 0xAC8616A9D58351C5ULL },
    { "60800215.534e-63", 0x3477DA62DEFD3E76ULL },
    { "-2343844771e-189", 0x9AA3739EBA314796ULL },
    { "0x1p0", 0x3FF0000000000000ULL },
    { "0x1p1", 0x4000000000000000ULL },
    { "0x1.8p1", 0x4008000000000000ULL },
    { "0x1p-1", 0x3FE0000000000000ULL },
    { "0x1.fffffffffffffp+1023", 0x7FEFFFFFFFFFFFFFULL },
    { "0x1p-1022", 0x10000000000000ULL },
    { "0x0.0000000000001p-1022", 0x1ULL },
    { "0x1p-1074", 0x1ULL },
    { "0x1p-1075", 0x0ULL },
    { "0x3p-1074", 0x3ULL },
    { "0x1.8p1023", 0x7FE8000000000000ULL },
    { "-0x1p0", 0xBFF0000000000000ULL },
    { "-0x1.8p1", 0xC008000000000000ULL },
    { "-0x1p-1074", 0x8000000000000001ULL },
    { "0x0p0", 0x0ULL },
    { "-0x0p0", 0x8000000000000000ULL },
    { "0x0.0p0", 0x0ULL },
    { "0X1P0", 0x3FF0000000000000ULL },
    { "0X1.8P4", 0x4038000000000000ULL },
    { "0x1.921fb54442d18p1", 0x400921FB54442D18ULL },
    { "0x1.ffffffffffffep+1023", 0x7FEFFFFFFFFFFFFEULL },
    { "0x06p-603", 0x1A68000000000000ULL },
    { "0x6.b2p-375", 0x28AAC80000000000ULL },
    { "0x0ac.7p-837", 0xC158E0000000000ULL },
    { "0x31dp527", 0x6178E80000000000ULL },
    { "0x9d7f.8p-878", 0xA03AFF000000000ULL },
    { "0x6f0fc.efp-37", 0x3ECBC3F3BC000000ULL },
    { "0x852c5e88fd.dp-302", 0x2F80A58BD11FBA00ULL },
    { "0x2b4c.2fp-653", 0x17F5A61780000000ULL },
    { "0xc3dp-941", 0x5D87A0000000000ULL },
    { "0x22.594ad7f60c9p-726", 0x12E12CA56BFB0648ULL },
    { "0xc9ecba35385p-1041", 0x1993D9746A70A00ULL },
    { "0xep-99", 0x39FC000000000000ULL },
    { "0x3p-416", 0x2608000000000000ULL },
    { "0x23e5p-729", 0x1331F28000000000ULL },
    { "0x5c4d.4a45p-356", 0x2A97135291400000ULL },
    { "0x25141c1ce5p-799", 0x10528A0E0E728000ULL },
    { "0x7a82.88b9b12p115", 0x480EA0A22E6C4800ULL },
    { "0x3p145", 0x4918000000000000ULL },
    { "0x904f.6ep754", 0x700209EDC0000000ULL },
    { "0xc33af7e471d52p-51", 0x3FF8675EFC8E3AA4ULL },
    { "0x36758d.07p-377", 0x29BB3AC683800000ULL },
    { "0x37dp-667", 0x16DBE80000000000ULL },
    { "0x41.0ep874", 0x76F0438000000000ULL },
    { "0xce4.88163e7e7p-555", 0x1DF9C9102C7CFCE0ULL },
    { "0x2.5p-644", 0x17C2800000000000ULL },
    { "0xd6d93277780fp-977", 0x5DADB264EEF01E0ULL },
    { "0x42da481fb43.5p213", 0x4FE0B69207ED0D40ULL },
    { "0xc54efda8a76p-35", 0x4078A9DFB514EC00ULL },
    { "0x5.a50ddp96", 0x4616943740000000ULL },
    { "0x1f55de.682331p-527", 0x204F55DE68233100ULL },
    { "0xcc6f0b217.4p-18", 0x41098DE1642E8000ULL },
    { "0x414.d5p-326", 0x2C30535400000000ULL },
    { "0x49d440b77b25.fp-750", 0x13F275102DDEC97CULL },
    { "0x24p981", 0x7D92000000000000ULL },
    { "0xb3d3cf.c7298p431", 0x5C567A79F8E53000ULL },
    { "0x6d3.c34d18ap737", 0x6EAB4F0D34628000ULL },
    { "0xa88.ep994", 0x7EC511C000000000ULL },
    { "0x2faa65d.b416p-499", 0x2257D532EDA0B000ULL },
    { "0x349319b7.16ap181", 0x4D1A498CDB8B5000ULL },
    { "0xf9f7.8d88p-301", 0x2E1F3EF1B1000000ULL },
};

struct ParseFloatCase {
    const char* input;
    unsigned long long bits;
};

static const ParseFloatCase kParseFloatCases[] = {
    { "0", 0x0ULL },
    { "-0", 0x80000000ULL },
    { "0.0", 0x0ULL },
    { "-0.0", 0x80000000ULL },
    { "1", 0x3F800000ULL },
    { "-1", 0xBF800000ULL },
    { "1.0", 0x3F800000ULL },
    { "1.5", 0x3FC00000ULL },
    { "-1.5", 0xBFC00000ULL },
    { "0.1", 0x3DCCCCCDULL },
    { "0.2", 0x3E4CCCCDULL },
    { "0.5", 0x3F000000ULL },
    { "1e0", 0x3F800000ULL },
    { "1E0", 0x3F800000ULL },
    { "1e1", 0x41200000ULL },
    { "1e-1", 0x3DCCCCCDULL },
    { "1e10", 0x501502F9ULL },
    { "1e-10", 0x2EDBE6FFULL },
    { "1e309", 0x7F800000ULL },
    { "-1e309", 0xFF800000ULL },
    { "1e-320", 0x0ULL },
    { "1e-400", 0x0ULL },
    { "-1e-400", 0x80000000ULL },
    { "4.9e-324", 0x0ULL },
    { "2.5e-324", 0x0ULL },
    { "2.2250738585072011e-308", 0x0ULL },
    { "2.2250738585072012e-308", 0x0ULL },
    { "2.2250738585072013e-308", 0x0ULL },
    { "2.2250738585072014e-308", 0x0ULL },
    { "0.000000000000000000000000001", 0x129E74D2ULL },
    { "123456789012345678901234567890", 0x6FC77488ULL },
    { "12345.6789", 0x4640E6B7ULL },
    { "0.30000000000000004", 0x3E99999AULL },
    { "9007199254740993", 0x5A000000ULL },
    { "18014398509481985", 0x5A800000ULL },
    { "1.0000000000000002", 0x3F800000ULL },
    { "1.0000000000000001", 0x3F800000ULL },
    { "5e-324", 0x0ULL },
    { "3e-324", 0x0ULL },
    { "2e-324", 0x0ULL },
    { "1e-323", 0x0ULL },
    { "0.0000", 0x0ULL },
    { "000.000", 0x0ULL },
    { "00012.5", 0x41480000ULL },
    { "1.", 0x3F800000ULL },
    { ".5", 0x3F000000ULL },
    { "-.5", 0xBF000000ULL },
    { "+.5", 0x3F000000ULL },
    { "+1.5", 0x3FC00000ULL },
    { "007", 0x40E00000ULL },
    { "0e0", 0x0ULL },
    { "0e100", 0x0ULL },
    { "0e-100", 0x0ULL },
    { "-0e0", 0x80000000ULL },
    { "1e0000000000000000000", 0x3F800000ULL },
    { "1e-1000000000000", 0x0ULL },
    { "1e1000000000000", 0x7F800000ULL },
    { "9876413e-121", 0x0ULL },
    { "+3.13e-60", 0x0ULL },
    { "+8.832e-220", 0x0ULL },
    { "+1e-146", 0x0ULL },
    { "4.059e-301", 0x0ULL },
    { "0812e-198", 0x0ULL },
    { "5.52e-10", 0x3017BB8CULL },
    { "396.342666e25", 0x6D4CE784ULL },
    { "28.0e-219", 0x0ULL },
    { "+16e-11", 0x2F2FEBFFULL },
    { "8e-281", 0x0ULL },
    { "-8e-250", 0x80000000ULL },
    { "-231e-184", 0x80000000ULL },
    { "7.1815671e-61", 0x0ULL },
    { "761.79998e-192", 0x0ULL },
    { "1e-156", 0x0ULL },
    { "81.26e13", 0x5838C38CULL },
    { "+8839901e304", 0x7F800000ULL },
    { "5e-55", 0x0ULL },
    { "-866.11531e-128", 0x80000000ULL },
    { "+725e2", 0x478D9A00ULL },
    { "-19.7946939e-13", 0xAC0B4AF3ULL },
    { "7.39e-48", 0x0ULL },
    { "-780.09e-9", 0xB5516760ULL },
    { "83115965e-196", 0x0ULL },
    { "-3793.0e306", 0xFF800000ULL },
    { "9.2e-187", 0x0ULL },
    { "456030e-98", 0x0ULL },
    { "7.0e-111", 0x0ULL },
    { "26e-255", 0x0ULL },
    { "3.03274e-211", 0x0ULL },
    { "+57940645e-80", 0x0ULL },
    { "17900221e-136", 0x0ULL },
    { "5.624e-267", 0x0ULL },
    { "8190608e-283", 0x0ULL },
    { "3e-283", 0x0ULL },
    { "-3034.207e-123", 0x80000000ULL },
    { "8e-111", 0x0ULL },
    { "-1606e-160", 0x80000000ULL },
    { "-9e-59", 0x80000000ULL },
    { "+9025.72e21", 0x68EEE8A8ULL },
    { "3.89819e-37", 0x304A606ULL },
    { "+792.90e-190", 0x0ULL },
    { "-89.298705e-85", 0x80000000ULL },
    { "-217.39000e-62", 0x80000000ULL },
    { "-392.037445e-225", 0x80000000ULL },
    { "+63612.6474e-86", 0x0ULL },
    { "2.8e-57", 0x0ULL },
    { "-1560e-229", 0x80000000ULL },
    { "1.5e-57", 0x0ULL },
    { "-40e-125", 0x80000000ULL },
    { "0x1p0", 0x3F800000ULL },
    { "0x1p1", 0x40000000ULL },
    { "0x1.8p1", 0x40400000ULL },
    { "0x1p-1", 0x3F000000ULL },
    { "0x1p-1022", 0x0ULL },
    { "0x0.0000000000001p-1022", 0x0ULL },
    { "0x1p-1074", 0x0ULL },
    { "0x1p-1075", 0x0ULL },
    { "0x3p-1074", 0x0ULL },
    { "-0x1p0", 0xBF800000ULL },
    { "-0x1.8p1", 0xC0400000ULL },
    { "-0x1p-1074", 0x80000000ULL },
    { "0x0p0", 0x0ULL },
    { "-0x0p0", 0x80000000ULL },
    { "0x0.0p0", 0x0ULL },
    { "0X1P0", 0x3F800000ULL },
    { "0X1.8P4", 0x41C00000ULL },
    { "0x1.921fb54442d18p1", 0x40490FDBULL },
    { "0x7.fp-465", 0x0ULL },
    { "0x5fa7.5p-1062", 0x0ULL },
    { "0x86285p-136", 0x5062850ULL },
    { "0x099.62ap-150", 0x4DULL },
    { "0xb.ap122", 0x7E3A0000ULL },
    { "0x2fa35p-1035", 0x0ULL },
    { "0xbf118p7", 0x4CBF1180ULL },
    { "0xbp-633", 0x0ULL },
    { "0x0p300", 0x0ULL },
    { "0x5a420.7p-986", 0x0ULL },
    { "0x8.1c5p16", 0x4901C500ULL },
    { "0x698p-717", 0x0ULL },
    { "0x5cc9p-711", 0x0ULL },
    { "0x6a8.e3p-406", 0x0ULL },
    { "0xcp-515", 0x0ULL },
    { "0xb6cp-772", 0x0ULL },
    { "0xf73p-8", 0x41773000ULL },
    { "0x15.0ap-513", 0x0ULL },
    { "0xfp-565", 0x0ULL },
};

static const char* BAD_NUMBERS[] = {
    "",
    " ",
    "  ",
    "abc",
    "1.2.3",
    "1e",
    "1e+",
    "1e-",
    "--1",
    "++1",
    "+-1",
    "0x",
    "0x1p",
    "0x1.8p",
    "+",
    "-",
    ".",
    "..",
    "1,000",
    "1 2",
    "NaNx",
    "Infinityx",
    "1.2e3.4",
    "0xzz",
    "e10",
    ".e1",
    "1e1.5",
    "1_000",
    "0x1p1.5",
    "--",
    "1.2e",
};

TEST(StringTest, ParseDoubleMatchesTheRoundToNearestValue)
{
    for (Integer i = 0; i < (Integer)(sizeof(kParseDoubleCases) / sizeof(kParseDoubleCases[0])); ++i) {
        const ParseDoubleCase& c = kParseDoubleCases[i];
        unsigned long long got = (unsigned long long)ParseDoubleBits(c.input);
        EXPECT_EQ(c.bits, got) << "parseDouble: " << c.input;
    }
}

TEST(StringTest, ParseFloatMatchesTheRoundToNearestValue)
{
    for (Integer i = 0; i < (Integer)(sizeof(kParseFloatCases) / sizeof(kParseFloatCases[0])); ++i) {
        const ParseFloatCase& c = kParseFloatCases[i];
        unsigned int got = (unsigned int)ParseFloatBits(c.input);
        EXPECT_EQ((unsigned int)c.bits, got) << "parseFloat: " << c.input;
    }
}

TEST(StringTest, ParseOfTheNamedValues)
{
    Double d = 0;
    EXPECT_EQ(NOERROR, StringUtils::ParseDouble(String("Infinity"), d));
    EXPECT_TRUE(d == IDouble::POSITIVE_INFINITY);
    EXPECT_EQ(NOERROR, StringUtils::ParseDouble(String("-Infinity"), d));
    EXPECT_TRUE(d == IDouble::NEGATIVE_INFINITY);
    EXPECT_EQ(NOERROR, StringUtils::ParseDouble(String("NaN"), d));
    EXPECT_TRUE(d != d);

    Float f = 0;
    EXPECT_EQ(NOERROR, StringUtils::ParseFloat(String("Infinity"), f));
    EXPECT_TRUE(f == IFloat::POSITIVE_INFINITY);
    EXPECT_EQ(NOERROR, StringUtils::ParseFloat(String("-Infinity"), f));
    EXPECT_TRUE(f == IFloat::NEGATIVE_INFINITY);
    EXPECT_EQ(NOERROR, StringUtils::ParseFloat(String("NaN"), f));
    EXPECT_TRUE(f != f);
}

TEST(StringTest, ParseDoubleOfWhatIsNotANumberIsRefused)
{
    for (Integer i = 0; i < (Integer)(sizeof(BAD_NUMBERS) / sizeof(BAD_NUMBERS[0])); ++i) {
        Double value = 12345.0;
        ECode ec = StringUtils::ParseDouble(String(BAD_NUMBERS[i]), value);
        EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION, ec) << "parseDouble: " << BAD_NUMBERS[i];
    }
}

TEST(StringTest, ParseFloatOfWhatIsNotANumberIsRefused)
{
    for (Integer i = 0; i < (Integer)(sizeof(BAD_NUMBERS) / sizeof(BAD_NUMBERS[0])); ++i) {
        Float value = 12345.0f;
        ECode ec = StringUtils::ParseFloat(String(BAD_NUMBERS[i]), value);
        EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION, ec) << "parseFloat: " << BAD_NUMBERS[i];
    }
}


int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

/**
 * Reading bytes as text in a named charset. The text handed in is not text at
 * all: it is the bytes of a stream, each held in one character -- which is how
 * a byte array stream hands its content over -- and the name says in which
 * charset those bytes are to be read.
 *
 * "e4 b8 ad" is the three bytes of the two-byte-wide form of one character in
 * utf-8, and that character is what reading them as utf-8 must give: U+4E2D.
 * Reading the same three bytes as ascii gives three replacement characters,
 * because no byte of them stands alone in ascii.
 */
TEST(StringUtilsTest, ReadsBytesAsTextInANamedCharset)
{
    Array<Char> bytes(3);
    bytes[0] = (Char)0xe4;
    bytes[1] = (Char)0xb8;
    bytes[2] = (Char)0xad;
    String asBytes(bytes);

    String decoded;
    EXPECT_EQ(NOERROR, StringUtils::ToString(asBytes, String("utf-8"), decoded));
    EXPECT_EQ(1, decoded.GetLength());
    EXPECT_EQ(0x4E2D, (Integer)decoded.GetChar(0));

    String fromAscii;
    EXPECT_EQ(NOERROR, StringUtils::ToString(asBytes, String("ascii"), fromAscii));
    EXPECT_EQ(3, fromAscii.GetLength());
    for (Integer i = 0;  i < 3;  i++) {
        EXPECT_EQ(0xFFFD, (Integer)fromAscii.GetChar(i));
    }

    // a name that names no charset is the one refusal java makes here
    String nothing;
    EXPECT_EQ(como::io::E_UNSUPPORTED_ENCODING_EXCEPTION,
            StringUtils::ToString(asBytes, String("no-such-charset"), nothing));
}
