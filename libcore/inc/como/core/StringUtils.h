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

#ifndef COMO_CORE_STRINGUTILS_H_
#define COMO_CORE_STRINGUTILS_H_

#include "como.util.IComparator.h"
#include "como.util.ILocale.h"
#include <comosp.h>

using como::util::IComparator;
using como::util::ILocale;

namespace como {
namespace core {

class COM_PUBLIC StringUtils {
public:
    static ECode ParseByte(
        /* [in] */ const String& s,
        /* [out] */ Byte& value);

    static ECode ParseByte(
        /* [in] */ const String& s,
        /* [in] */ Integer radix,
        /* [out] */ Byte& value);

    static ECode ParseShort(
        /* [in] */ const String& s,
        /* [out] */ Short& value);

    static ECode ParseShort(
        /* [in] */ const String& s,
        /* [in] */ Integer radix,
        /* [out] */ Short& value);

    static ECode ParseInteger(
        /* [in] */ const String& s,
        /* [out] */ Integer& value);

    static ECode ParseInteger(
        /* [in] */ const String& s,
        /* [in] */ Integer radix,
        /* [out] */ Integer& value);

    static ECode ParseLong(
        /* [in] */ const String& s,
        /* [out] */ Long& value);

    /**
     * Reads the text as a number written in radix and read as though it had no
     * sign, which is what java.lang.Integer.parseUnsignedInt does: a leading
     * '+' is allowed, everything else that is not a digit of that radix is
     * refused with E_NUMBER_FORMAT_EXCEPTION, and so is a number past
     * 4294967295.
     */
    static ECode ParseUnsignedInteger(
        /* [in] */ const String& s,
        /* [in] */ Integer radix,
        /* [out] */ Integer& value);

    /**
     * As ParseUnsignedInteger above in radix ten, which is what
     * java.lang.Integer.parseUnsignedInt(String) does.
     */
    static ECode ParseUnsignedInteger(
        /* [in] */ const String& s,
        /* [out] */ Integer& value);

    /**
     * Reads the text as a number written in radix and read as though it had no
     * sign, which is what java.lang.Long.parseUnsignedLong does: a leading '+'
     * is allowed, everything else that is not a digit of that radix is refused
     * with E_NUMBER_FORMAT_EXCEPTION, and so is a number past
     * 18446744073709551615.
     */
    static ECode ParseUnsignedLong(
        /* [in] */ const String& s,
        /* [in] */ Integer radix,
        /* [out] */ Long& value);

    /**
     * As ParseUnsignedLong above in radix ten, which is what
     * java.lang.Long.parseUnsignedLong(String) does.
     */
    static ECode ParseUnsignedLong(
        /* [in] */ const String& s,
        /* [out] */ Long& value);

    static ECode ParseLong(
        /* [in] */ const String& s,
        /* [in] */ Integer radix,
        /* [out] */ Long& value);

    static ECode ParseFloat(
        /* [in] */ const String& s,
        /* [out] */ Float& value);

    static ECode ParseDouble(
        /* [in] */ const String& s,
        /* [out] */ Double& value);

    /*
     * Takes apart a number written the way a Java source may write it, which
     * is what java.lang.Byte.decode and its three brothers read: a text
     * beginning "0x", "0X" or "#" is written in radix sixteen, one beginning
     * "0" in radix eight, and any other in radix ten. The sign, if there is
     * one, is kept in front of the digits handed back, so that the number
     * can be read by whichever Parse* fits the type.
     */
    static ECode RadixAndNumberOfTheText(
        /* [in] */ const String& text,
        /* [out] */ Integer& radix,
        /* [out] */ String& number);

    static String ToString(
        /* [in] */ Boolean b);

    static String ToString(
        /* [in] */ Byte b);

    static String ToString(
        /* [in] */ Short b);

    static String ToString(
        /* [in] */ Integer i);

    static String ToString(
        /* [in] */ Integer i,
        /* [in] */ Integer radix);

    static String ToString(
        /* [in] */ Long i);

    static String ToString(
        /* [in] */ Long i,
        /* [in] */ Integer radix);

    static String ToString(
        /* [in] */ Float f);

    static String ToString(
        /* [in] */ Double d);

    static String ToOctalString(
        /* [in] */ Integer i);

    static String ToOctalString(
        /* [in] */ Long i);

    static String ToHexString(
        /* [in] */ Integer i,
        /* [in] */ Boolean upperCase = false,
        /* [in] */ Integer minWidth = 0);

    static String ToHexString(
        /* [in] */ Long i,
        /* [in] */ Boolean upperCase = false);

    static String ToHexString(
        /* [in] */ Double d);

    static ECode ToString(
        /* [in] */ const String& str,
        /* [in] */ const String& charsetName,
        /* [out] */ String& decodedStr);

    static ECode ReplaceFirst(
        /* [in] */ const String& input,
        /* [in] */ const String& regex,
        /* [in] */ const String& replacement,
        /* [out] */ String& result);

    static ECode ReplaceAll(
        /* [in] */ const String& input,
        /* [in] */ const String& regex,
        /* [in] */ const String& replacement,
        /* [out] */ String& result);

    static Array<String> Split(
        /* [in] */ const String& input,
        /* [in] */ const String& regex);

    static Array<String> Split(
        /* [in] */ const String& input,
        /* [in] */ const String& regex,
        /* [in] */ Integer limit);

    static String Format(
        /* [in] */ const String& format,
        /* [in] */ const Array<IInterface*>* args);

    static String Format(
        /* [in] */ ILocale* l,
        /* [in] */ const String& format,
        /* [in] */ const Array<IInterface*>* args);

    static AutoPtr<IComparator> GetStringCASE_INSENSITIVE_ORDER();

private:
    StringUtils();
    StringUtils(const StringUtils&);
    ~StringUtils();
};

inline ECode StringUtils::ParseByte(
    /* [in] */ const String& s,
    /* [out] */ Byte& value) {
    return ParseByte(s, 10, value);
}

inline ECode StringUtils::ParseShort(
    /* [in] */ const String& s,
    /* [out] */ Short& value) {
    return ParseShort(s, 10, value);
}

inline ECode StringUtils::ParseInteger(
    /* [in] */ const String& s,
    /* [out] */ Integer& value) {
    return ParseInteger(s, 10, value);
}

inline ECode StringUtils::ParseLong(
    /* [in] */ const String& s,
    /* [out] */ Long& value) {
    return ParseLong(s, 10, value);
}

inline ECode StringUtils::ParseUnsignedInteger(
    /* [in] */ const String& s,
    /* [out] */ Integer& value) {
    return ParseUnsignedInteger(s, 10, value);
}

inline ECode StringUtils::ParseUnsignedLong(
    /* [in] */ const String& s,
    /* [out] */ Long& value) {
    return ParseUnsignedLong(s, 10, value);
}

inline String StringUtils::ToString(
    /* [in] */ Boolean b) {
    return b ? "true" : "false";
}

inline String StringUtils::ToString(
    /* [in] */ Byte b) {
    return ToString(static_cast<Integer>(b));
}

inline String StringUtils::ToString(
    /* [in] */ Short b) {
    return ToString(static_cast<Integer>(b));
}

inline Array<String> StringUtils::Split(
    /* [in] */ const String& input,
    /* [in] */ const String& regex) {
    return Split(input, regex, 0);
}

}  // namespace core
}  // namespace como

#endif  // COMO_CORE_STRINGUTILS_H_
