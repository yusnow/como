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

#include "como/net/CURI.h"
#include <string.h>

namespace como {
namespace net {

COMO_INTERFACE_IMPL_1(CURI, Object, IURI);

COMO_OBJECT_IMPL(CURI);

namespace {

typedef Boolean (*CharClass)(Char c);

/**
 * Tells whether c belongs to the given NUL terminated ASCII character set.
 */
Boolean InSet(
    /* [in] */ Char c,
    /* [in] */ const char* set)
{
    if (c <= 0 || c > 127) {
        return false;
    }
    for (const char* p = set; *p != '\0'; p++) {
        if (c == (Char)*p) {
            return true;
        }
    }
    return false;
}

/*
 * The RFC 2396 character classes, the counterparts of the low/high mask
 * pairs of java.net.URI.
 */

Boolean IsDigit(Char c)
{
    return c >= '0' && c <= '9';
}

Boolean IsHexDigit(Char c)
{
    return IsDigit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

Boolean IsAlpha(Char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

Boolean IsAlphaNum(Char c)
{
    return IsAlpha(c) || IsDigit(c);
}

// mark = "-" | "_" | "." | "!" | "~" | "*" | "'" | "(" | ")"
Boolean IsMark(Char c)
{
    return InSet(c, "-_.!~*'()");
}

// unreserved = alphanum | mark
Boolean IsUnreserved(Char c)
{
    return IsAlphaNum(c) || IsMark(c);
}

// reserved = ";" | "/" | "?" | ":" | "@" | "&" | "=" | "+" | "$" | "," |
//            "[" | "]"
Boolean IsReserved(Char c)
{
    return InSet(c, ";/?:@&=+$,[]");
}

// uric = reserved | unreserved | escaped
Boolean IsUric(Char c)
{
    return IsReserved(c) || IsUnreserved(c);
}

// pchar = unreserved | escaped | ":" | "@" | "&" | "=" | "+" | "$" | ","
Boolean IsPchar(Char c)
{
    return IsUnreserved(c) || InSet(c, ":@&=+$,");
}

// All valid path characters: the pchar set plus ";" and "/"
Boolean IsPath(Char c)
{
    return IsPchar(c) || InSet(c, ";/");
}

// userinfo = *( unreserved | escaped | ";" | ":" | "&" | "=" | "+" |
//               "$" | "," )
Boolean IsUserInfo(Char c)
{
    return IsUnreserved(c) || InSet(c, ";:&=+$,");
}

// reg_name = 1*( unreserved | escaped | "$" | "," | ";" | ":" | "@" |
//                "&" | "=" | "+" )
Boolean IsRegName(Char c)
{
    return IsUnreserved(c) || InSet(c, "$,;:@&=+");
}

// All valid characters for a server based authority
Boolean IsServer(Char c)
{
    return IsUserInfo(c) || IsAlphaNum(c) || c == '-' || InSet(c, ".:@[]");
}

// Server based authority that carries a literal IPv6 address, in which a
// "%" starts a scope id rather than an escape sequence
Boolean IsServerPercent(Char c)
{
    return IsServer(c) || c == '%';
}

// scheme = alpha *( alpha | digit | "+" | "-" | "." )
Boolean IsScheme(Char c)
{
    return IsAlphaNum(c) || InSet(c, "+-.");
}

// domainlabel = alphanum | alphanum *( alphanum | "-" | "_" ) alphanum
Boolean IsDomainLabel(Char c)
{
    return IsAlphaNum(c) || c == '-' || c == '_';
}

Boolean IsDigitOrDot(Char c)
{
    return IsDigit(c) || c == '.';
}

Boolean IsISOControl(Char c)
{
    return c <= 0x1F || (c >= 0x7F && c <= 0x9F);
}

Boolean IsSpaceChar(Char c)
{
    return c == 0x20 || c == 0xA0 || (c >= 0x2000 && c <= 0x200A) || c == 0x2028 || c == 0x2029 ||
           c == 0x202F || c == 0x205F || c == 0x3000;
}

/** The components a URI is made of. */
struct UriParts {
    /** The scheme name, unset for a relative URI. */
    String scheme;

    /** The scheme specific part. */
    String schemeSpecificPart;

    /** The authority, unset when it is not defined. */
    String authority;

    /** The user info of a server based authority. */
    String userInfo;

    /** The host of a server based authority. */
    String host;

    /** The port of a server based authority, -1 when absent. */
    Integer port = -1;

    /** The path. */
    String path;

    /** The query. */
    String query;

    /** The fragment. */
    String fragment;

    /** Tells whether the scheme specific part is opaque. */
    Boolean opaque = false;
};

/**
 * The RFC 2396 parser, a port of the private Parser class of java.net.URI.
 *
 * Where java.net.URI throws a URISyntaxException the parser here records
 * E_URI_SYNTAX_EXCEPTION in mStatus: every method that can fail sets it, and
 * the callers check it before using the position the method returned. The
 * one place where the difference is visible is the ambiguity between a
 * server based and a registry based authority, which java.net.URI resolves
 * by catching the exception of the first attempt; ParseServer therefore
 * reports its failure through its own return value, so that the authority
 * can still be retried as a registry based one.
 */
class UriParser {
public:
    UriParser(
        /* [in] */ const String& spec,
        /* [in] */ UriParts& parts)
        : mSpec(spec), mChars(spec.GetChars()), mLen(spec.GetLength()), mParts(parts)
    {
    }

    ECode Parse(
        /* [in] */ Boolean requireServerAuthority)
    {
        mStatus = NOERROR;
        mRequireServerAuthority = requireServerAuthority;

        Integer p = Scan(0, mLen, "/?#", ":");
        if (p >= 0 && At(p, mLen, ':')) {
            if (p == 0) {
                mStatus = E_URI_SYNTAX_EXCEPTION;  // scheme name expected
                return mStatus;
            }
            if (!CheckChars(0, 1, IsAlpha, false)) {
                return mStatus;
            }
            if (!CheckChars(1, p, IsScheme, false)) {
                return mStatus;
            }
            mParts.scheme = Range(0, p);
            p++;
            Integer ssp = p;
            if (At(p, mLen, '/')) {
                p = ParseHierarchical(p, mLen);
                if (FAILED(mStatus)) {
                    return mStatus;
                }
            } else {
                Integer q = Scan(p, mLen, nullptr, "#");
                if (q <= p) {
                    mStatus = E_URI_SYNTAX_EXCEPTION;  // opaque part expected
                    return mStatus;
                }
                if (!CheckChars(p, q, IsUric, true)) {
                    return mStatus;
                }
                p = q;
            }
            mParts.schemeSpecificPart = Range(ssp, p);
        } else {
            Integer ssp = 0;
            p = ParseHierarchical(0, mLen);
            if (FAILED(mStatus)) {
                return mStatus;
            }
            mParts.schemeSpecificPart = Range(ssp, p);
        }

        if (At(p, mLen, '#')) {
            if (!CheckChars(p + 1, mLen, IsUric, true)) {
                return mStatus;
            }
            mParts.fragment = Range(p + 1, mLen);
            p = mLen;
        }
        if (p < mLen) {
            mStatus = E_URI_SYNTAX_EXCEPTION;  // end of URI expected
            return mStatus;
        }

        // The counterpart of URI.isOpaque(): an absolute URI whose scheme
        // specific part does not start with a slash is opaque.
        mParts.opaque = !mParts.scheme.IsNull() && (mParts.schemeSpecificPart.GetLength() == 0 ||
                                                    mParts.schemeSpecificPart.GetChar(0) != '/');
        return NOERROR;
    }

private:
    /** Returns the substring of [start, end). */
    String Range(Integer start, Integer end)
    {
        if (end <= start) {
            return String("");
        }
        return String(mChars, start, end - start);
    }

    Boolean At(Integer p, Integer end, Char c)
    {
        return p < end && mChars[p] == c;
    }

    Boolean At(Integer p, Integer end, const char* s)
    {
        Integer sn = (Integer)strlen(s);
        if (sn > end - p) {
            return false;
        }
        Integer i = 0;
        Integer q = p;
        while (i < sn) {
            if (mChars[q++] != (Char)s[i]) {
                break;
            }
            i++;
        }
        return i == sn;
    }

    /**
     * Scans forward from start. Stops at the first character of err (the
     * scan fails then, and -1 is returned), or at the first character of
     * stop, or at the end.
     */
    Integer Scan(Integer start, Integer end, const char* err, const char* stop)
    {
        Integer p = start;
        while (p < end) {
            Char c = mChars[p];
            if (nullptr != err && InSet(c, err)) {
                return -1;
            }
            if (nullptr != stop && InSet(c, stop)) {
                break;
            }
            p++;
        }
        return p;
    }

    /** Scans the specific character c, returns start + 1 when it matches. */
    Integer Scan(Integer start, Integer end, Char c)
    {
        if (start < end && mChars[start] == c) {
            return start + 1;
        }
        return start;
    }

    /**
     * Scans a potential escape sequence. Returns the position after it when
     * one was scanned, start when there was none, and -1 when the escape
     * pair is malformed.
     */
    Integer ScanEscape(Integer start, Integer end, Char c)
    {
        if (c == '%') {
            // Process an escape pair
            if (start + 3 <= end && IsHexDigit(mChars[start + 1]) &&
                IsHexDigit(mChars[start + 2])) {
                return start + 3;
            }
            mStatus = E_URI_SYNTAX_EXCEPTION;  // malformed escape pair
            return -1;
        }
        if (c > 128 && !IsSpaceChar(c) && !IsISOControl(c)) {
            // Allow unescaped but visible non-US-ASCII characters
            return start + 1;
        }
        return start;
    }

    /** Scans the characters that match the given class. */
    Integer ScanClass(Integer start, Integer end, CharClass klass, Boolean allowEscapes)
    {
        Integer p = start;
        while (p < end) {
            Char c = mChars[p];
            if (klass(c)) {
                p++;
                continue;
            }
            if (allowEscapes) {
                Integer q = ScanEscape(p, end, c);
                if (q < 0) {
                    return -1;
                }
                if (q > p) {
                    p = q;
                    continue;
                }
            }
            break;
        }
        return p;
    }

    /** Checks that every character of [start, end) matches the given class. */
    Boolean CheckChars(Integer start, Integer end, CharClass klass, Boolean allowEscapes)
    {
        Integer p = ScanClass(start, end, klass, allowEscapes);
        if (p >= end) {
            return true;
        }
        mStatus = E_URI_SYNTAX_EXCEPTION;  // illegal character
        return false;
    }

    // [<scheme>:]<scheme-specific-part>[#<fragment>] is handled by Parse(),
    // the two methods that follow scan its components.

    // [//authority]<path>[?<query>]
    //
    // DEVIATION from RFC 2396: an empty authority component is allowed as
    // long as it is followed by a non empty path, query component or
    // fragment component, so that URIs such as "file:///foo/bar" parse.
    //
    // DEVIATION from RFC 2396: an empty relative path is allowed, so that
    // "#f" parses as a relative URI with an empty path.
    Integer ParseHierarchical(Integer start, Integer end)
    {
        Integer p = start;
        if (At(p, end, '/') && At(p + 1, end, '/')) {
            p += 2;
            Integer q = Scan(p, end, nullptr, "/?#");
            if (q > p) {
                p = ParseAuthority(p, q);
                if (FAILED(mStatus)) {
                    return p;
                }
            } else if (q < end) {
                // DEVIATION: an empty authority is allowed when it is
                // followed by a non empty path, query or fragment
            } else {
                mStatus = E_URI_SYNTAX_EXCEPTION;  // authority expected
                return p;
            }
        }
        Integer q = Scan(p, end, nullptr, "?#");
        if (!CheckChars(p, q, IsPath, true)) {
            return q;
        }
        mParts.path = Range(p, q);
        p = q;
        if (At(p, end, '?')) {
            p++;
            q = Scan(p, end, nullptr, "#");
            if (!CheckChars(p, q, IsUric, true)) {
                return q;
            }
            mParts.query = Range(p, q);
            p = q;
        }
        return p;
    }

    // authority = server | reg_name
    //
    // Ambiguity: an authority that is a registry name rather than a server
    // might have a prefix that parses as a server. The fact that the
    // authority is always followed by '/' or the end of the input is used to
    // resolve this: if the complete authority does not parse as a server
    // then it is parsed as a registry name.
    Integer ParseAuthority(Integer start, Integer end)
    {
        Integer p = start;

        Boolean serverChars;
        Boolean regChars;

        // java.net.URI decides here whether the authority carries a literal
        // IPv6 address by scanning for a ']', and falls back to the plain
        // server character class when there is none. That scan can only stop
        // at the end of the authority, so the test is always true and the
        // class that accepts a literal '%' is always the one used. The
        // behaviour is kept as it is.
        serverChars = (ScanClass(p, end, IsServerPercent, true) == end);
        if (FAILED(mStatus)) {
            return end;
        }
        regChars = (ScanClass(p, end, IsRegName, true) == end);
        if (FAILED(mStatus)) {
            return end;
        }

        if (regChars && !serverChars) {
            // Must be a registry based authority
            mParts.authority = Range(p, end);
            return end;
        }

        Integer q = p;
        ECode serverError = NOERROR;

        if (serverChars) {
            // It might be, and probably is, a server based authority, so
            // attempt to parse it as such. If the attempt fails it is tried
            // as a registry based authority instead.
            ECode ec = ParseServer(p, end, q);
            if (SUCCEEDED(ec)) {
                if (q < end) {
                    mStatus = E_URI_SYNTAX_EXCEPTION;  // end of authority expected
                    return end;
                }
                mParts.authority = Range(p, end);
            } else {
                // Undo the results of the failed parse
                mParts.userInfo = String();
                mParts.host = String();
                mParts.port = -1;
                if (mRequireServerAuthority) {
                    mStatus = ec;
                    return end;
                }
                // Save the error in case it does not parse as a registry
                // based authority either. java.net.URI catches the exception
                // of the failed attempt here, so the failure the attempt
                // recorded has to be dropped as well.
                serverError = ec;
                mStatus = NOERROR;
                q = p;
            }
        }

        if (q < end) {
            if (regChars) {
                mParts.authority = Range(p, end);
            } else if (serverError != NOERROR) {
                // It was probably a malformed IPv6 address
                mStatus = serverError;
            } else {
                mStatus = E_URI_SYNTAX_EXCEPTION;  // illegal character in the authority
            }
        }
        return end;
    }

    // [<userinfo>@]<host>[:<port>]
    ECode ParseServer(Integer start, Integer end, Integer& result)
    {
        Integer p = start;
        Integer q;

        // userinfo
        q = Scan(p, end, "/?#", "@");
        if (q >= p && At(q, end, '@')) {
            if (!CheckChars(p, q, IsUserInfo, true)) {
                return mStatus;
            }
            mParts.userInfo = Range(p, q);
            p = q + 1;  // Skip '@'
        }

        // hostname, IPv4 address, or IPv6 address
        if (At(p, end, '[')) {
            // DEVIATION from RFC 2396: IPv6 addresses are supported, per
            // RFC 2732
            p++;
            q = Scan(p, end, "/?#", "]");
            if (q > p && At(q, end, ']')) {
                // Look for a "%" scope id
                Integer r = Scan(p, q, nullptr, "%");
                if (r > p) {
                    Integer hostEnd = ParseIPv6Reference(p, r);
                    if (FAILED(mStatus)) {
                        return mStatus;
                    }
                    if (r + 1 == q) {
                        return E_URI_SYNTAX_EXCEPTION;  // scope id expected
                    }
                    if (!CheckChars(r + 1, q, IsAlphaNum, false)) {
                        return mStatus;
                    }
                    (void)hostEnd;
                } else {
                    ParseIPv6Reference(p, q);
                    if (FAILED(mStatus)) {
                        return mStatus;
                    }
                }
                mParts.host = Range(p - 1, q + 1);
                p = q + 1;
            } else {
                return E_URI_SYNTAX_EXCEPTION;  // closing bracket expected
            }
        } else {
            q = ParseIPv4Address(p, end);
            if (q <= p) {
                q = ParseHostname(p, end);
                if (FAILED(mStatus)) {
                    return mStatus;
                }
            }
            p = q;
        }

        // port
        if (At(p, end, ':')) {
            p++;
            q = Scan(p, end, nullptr, "/");
            if (q > p) {
                if (!CheckChars(p, q, IsDigit, false)) {
                    return mStatus;
                }
                if (!ToInteger(p, q, mParts.port)) {
                    return E_URI_SYNTAX_EXCEPTION;  // malformed port number
                }
                p = q;
            }
        }
        if (p < end) {
            return E_URI_SYNTAX_EXCEPTION;  // port number expected
        }

        result = p;
        return NOERROR;
    }

    /** Scans a non empty string of decimal digits that fits in an Integer. */
    Boolean ToInteger(Integer start, Integer end, Integer& value)
    {
        Long result = 0;
        for (Integer i = start; i < end; i++) {
            Char c = mChars[i];
            if (!IsDigit(c)) {
                return false;
            }
            result = result * 10 + (c - '0');
            if (result > 0x7FFFFFFFLL) {
                return false;
            }
        }
        value = (Integer)result;
        return true;
    }

    /** Scans a string of decimal digits whose value fits in a byte. */
    Integer ScanByte(Integer start, Integer end)
    {
        Integer q = ScanClass(start, end, IsDigit, false);
        if (q <= start) {
            return q;
        }
        Integer value = 0;
        for (Integer i = start; i < q; i++) {
            value = value * 10 + (mChars[i] - '0');
            if (value > 255) {
                return start;
            }
        }
        return q;
    }

    /**
     * Scans an IPv4 address. Returns NOERROR with result set to -1 when the
     * given interval does not contain an IPv4 address at all, NOERROR with
     * result set to the first position after it on success, and
     * E_URI_SYNTAX_EXCEPTION when the interval holds something that looks
     * like an IPv4 address but is not a legal one.
     */
    ECode ScanIPv4Address(Integer start, Integer end, Boolean strict, Integer& result)
    {
        Integer p = start;
        Integer q = start;
        Integer m = ScanClass(p, end, IsDigitOrDot, false);
        if (m <= p || (strict && m != end)) {
            result = -1;
            return NOERROR;
        }
        for (;;) {
            // Per RFC 2732: at most three digits per byte. Further
            // constraint: each element fits in a byte.
            if ((q = ScanByte(p, m)) <= p)
                break;
            p = q;
            if ((q = Scan(p, m, '.')) <= p)
                break;
            p = q;
            if ((q = ScanByte(p, m)) <= p)
                break;
            p = q;
            if ((q = Scan(p, m, '.')) <= p)
                break;
            p = q;
            if ((q = ScanByte(p, m)) <= p)
                break;
            p = q;
            if ((q = Scan(p, m, '.')) <= p)
                break;
            p = q;
            if ((q = ScanByte(p, m)) <= p)
                break;
            p = q;
            if (q < m)
                break;
            result = q;
            return NOERROR;
        }
        return E_URI_SYNTAX_EXCEPTION;  // malformed IPv4 address
    }

    /**
     * Attempts to parse an IPv4 address, returning -1 on failure but
     * allowing the given interval to contain [:<characters>] after the
     * address.
     */
    Integer ParseIPv4Address(Integer start, Integer end)
    {
        Integer p = -1;
        if (FAILED(ScanIPv4Address(start, end, false, p)) || p <= start) {
            return -1;
        }
        if (p < end && mChars[p] != ':') {
            // An IPv4 address is followed by something, and the only legal
            // character after an address is ":"
            return -1;
        }
        mParts.host = Range(start, p);
        return p;
    }

    /** Takes an IPv4 address, failing when the interval holds anything else. */
    Integer TakeIPv4Address(Integer start, Integer end)
    {
        Integer p = -1;
        if (FAILED(ScanIPv4Address(start, end, true, p)) || p <= start) {
            mStatus = E_URI_SYNTAX_EXCEPTION;  // IPv4 address expected
            return start;
        }
        return p;
    }

    // hostname      = domainlabel [ "." ] | 1*( domainlabel "." ) toplabel [ "." ]
    // domainlabel   = alphanum | alphanum *( alphanum | "-" | "_" ) alphanum
    // toplabel      = alpha | alpha *( alphanum | "-" | "_" ) alphanum
    Integer ParseHostname(Integer start, Integer end)
    {
        Integer p = start;
        Integer q;
        Integer l = -1;  // Start of the last parsed label

        do {
            // domainlabel = alphanum [ *( alphanum | "-" | "_" ) alphanum ]
            //
            // The RFCs do not permit underscores in hostnames, but URI has
            // to because a certain large website does not care about
            // standards and specs.
            q = ScanClass(p, end, IsAlphaNum, false);
            if (q <= p) {
                break;
            }
            l = p;
            p = q;
            q = ScanClass(p, end, IsDomainLabel, false);
            if (q > p) {
                if (mChars[q - 1] == '-') {
                    mStatus = E_URI_SYNTAX_EXCEPTION;  // illegal character in hostname
                    return p;
                }
                p = q;
            }
            q = Scan(p, end, '.');
            if (q <= p) {
                break;
            }
            p = q;
        } while (p < end);

        if (p < end && !At(p, end, ':')) {
            mStatus = E_URI_SYNTAX_EXCEPTION;  // illegal character in hostname
            return p;
        }
        if (l < 0) {
            mStatus = E_URI_SYNTAX_EXCEPTION;  // hostname expected
            return p;
        }
        // For a fully qualified hostname, check that the rightmost label
        // starts with an alpha character
        if (l > start && !IsAlpha(mChars[l])) {
            mStatus = E_URI_SYNTAX_EXCEPTION;  // illegal character in hostname
            return p;
        }
        mParts.host = Range(start, p);
        return p;
    }

    // IPv6 address parsing, from RFC 2373: IPv6 Addressing Architecture.
    //
    // The grammar of RFC 2373 Appendix B does not allow addresses of the
    // form ::12.34.56.78, so the following revised grammar is used:
    //
    //   IPv6address = hexseq [ ":" IPv4address ]
    //                 | hexseq [ "::" [ hexpost ] ]
    //                 | "::" [ hexpost ]
    //   hexpost     = hexseq | hexseq ":" IPv4address | IPv4address
    //   hexseq      = hex4 *( ":" hex4)
    //   hex4        = 1*4HEXDIG
    //
    // Additionally the address is constrained as follows:
    //
    //   i.  IPv6 addresses without compressed zeros should contain exactly
    //       16 bytes.
    //   ii. IPv6 addresses with compressed zeros should contain less than
    //       16 bytes.
    Integer ParseIPv6Reference(Integer start, Integer end)
    {
        Integer p = start;
        Integer q;
        Boolean compressedZeros = false;

        mIPv6ByteCount = 0;

        q = ScanHexSeq(p, end);
        if (FAILED(mStatus)) {
            return p;
        }

        if (q > p) {
            p = q;
            if (At(p, end, "::")) {
                compressedZeros = true;
                p = ScanHexPost(p + 2, end);
            } else if (At(p, end, ':')) {
                p = TakeIPv4Address(p + 1, end);
                mIPv6ByteCount += 4;
            }
        } else if (At(p, end, "::")) {
            compressedZeros = true;
            p = ScanHexPost(p + 2, end);
        }
        if (FAILED(mStatus)) {
            return p;
        }
        if (p < end) {
            mStatus = E_URI_SYNTAX_EXCEPTION;  // malformed IPv6 address
            return p;
        }
        if (mIPv6ByteCount > 16) {
            mStatus = E_URI_SYNTAX_EXCEPTION;  // IPv6 address too long
            return p;
        }
        if (!compressedZeros && mIPv6ByteCount < 16) {
            mStatus = E_URI_SYNTAX_EXCEPTION;  // IPv6 address too short
            return p;
        }
        if (compressedZeros && mIPv6ByteCount == 16) {
            mStatus = E_URI_SYNTAX_EXCEPTION;  // malformed IPv6 address
            return p;
        }
        return p;
    }

    /** Scans the part that follows a "::", or that of a leading "::". */
    Integer ScanHexPost(Integer start, Integer end)
    {
        Integer p = start;
        Integer q;

        if (p == end) {
            return p;
        }

        q = ScanHexSeq(p, end);
        if (FAILED(mStatus)) {
            return p;
        }
        if (q > p) {
            p = q;
            if (At(p, end, ':')) {
                p++;
                p = TakeIPv4Address(p, end);
                mIPv6ByteCount += 4;
            }
        } else {
            p = TakeIPv4Address(p, end);
            mIPv6ByteCount += 4;
        }
        return p;
    }

    /** Scans a hexadecimal sequence, returns -1 when there is none. */
    Integer ScanHexSeq(Integer start, Integer end)
    {
        Integer p = start;
        Integer q;

        q = ScanClass(p, end, IsHexDigit, false);
        if (q <= p) {
            return -1;
        }
        if (At(q, end, '.')) {  // Beginning of an IPv4 address
            return -1;
        }
        if (q > p + 4) {
            mStatus = E_URI_SYNTAX_EXCEPTION;  // IPv6 hexadecimal sequence too long
            return p;
        }
        mIPv6ByteCount += 2;
        p = q;
        while (p < end) {
            if (!At(p, end, ':')) {
                break;
            }
            if (At(p + 1, end, ':')) {
                break;  // "::"
            }
            p++;
            q = ScanClass(p, end, IsHexDigit, false);
            if (q <= p) {
                mStatus = E_URI_SYNTAX_EXCEPTION;  // digits for an IPv6 address expected
                return p;
            }
            if (At(q, end, '.')) {  // Beginning of an IPv4 address
                p--;
                break;
            }
            if (q > p + 4) {
                mStatus = E_URI_SYNTAX_EXCEPTION;
                return p;
            }
            mIPv6ByteCount += 2;
            p = q;
        }
        return p;
    }

private:
    /** The string being parsed. */
    String mSpec;

    /** The string being parsed, as code points. */
    Array<Char> mChars;

    /** The number of code points of the string being parsed. */
    Integer mLen;

    /** The parts the parser fills in. */
    UriParts& mParts;

    /** The first error the parser ran into, if any. */
    ECode mStatus = NOERROR;

    /** Tells whether a server based authority is mandatory. */
    Boolean mRequireServerAuthority = false;

    /** The number of bytes the IPv6 address scanned so far contains. */
    Integer mIPv6ByteCount = 0;
};

/** The value of an hexadecimal digit. */
Integer HexValue(Char c)
{
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    return c - 'A' + 10;
}

/**
 * Appends the characters that a UTF-8 encoded sequence stands for to out,
 * starting at outLen, and returns the length the sequence grew to. A byte
 * that neither starts nor continues a sequence is kept as it is.
 */
Integer AppendUtf8(
    /* [in] */ const Array<Byte>& bytes,
    /* [in] */ Integer count,
    /* [in] */ Array<Char>& out,
    /* [in] */ Integer outLen)
{
    Integer i = 0;
    while (i < count) {
        Integer b0 = (Integer)(unsigned char)bytes[i];
        Integer b1 = i + 1 < count ? (Integer)(unsigned char)bytes[i + 1] : 0;
        Integer b2 = i + 2 < count ? (Integer)(unsigned char)bytes[i + 2] : 0;
        Integer b3 = i + 3 < count ? (Integer)(unsigned char)bytes[i + 3] : 0;
        if (b0 < 0x80) {
            out[outLen++] = (Char)b0;
            i += 1;
        } else if ((b0 & 0xE0) == 0xC0 && (b1 & 0xC0) == 0x80) {
            out[outLen++] = (Char)(((b0 & 0x1F) << 6) | (b1 & 0x3F));
            i += 2;
        } else if ((b0 & 0xF0) == 0xE0 && (b1 & 0xC0) == 0x80 && (b2 & 0xC0) == 0x80) {
            out[outLen++] = (Char)(((b0 & 0x0F) << 12) | ((b1 & 0x3F) << 6) | (b2 & 0x3F));
            i += 3;
        } else if ((b0 & 0xF8) == 0xF0 && (b1 & 0xC0) == 0x80 && (b2 & 0xC0) == 0x80 &&
                   (b3 & 0xC0) == 0x80) {
            out[outLen++] = (Char)(((b0 & 0x07) << 18) | ((b1 & 0x3F) << 12) | ((b2 & 0x3F) << 6) |
                                   (b3 & 0x3F));
            i += 4;
        } else {
            out[outLen++] = (Char)b0;
            i += 1;
        }
    }
    return outLen;
}

/**
 * The counterpart of the private decode() method of java.net.URI: every
 * sequence of escaped octets is decoded as a UTF-8 encoded character. This
 * is what turns the raw form of a component into the form the accessors of
 * IURI report.
 *
 * java.net.URI reports a malformed escape pair as an IllegalArgumentException.
 * By the time a component gets here its escapes have all been validated by
 * the parser, except in the scope id of a literal IPv6 address, where '%' is
 * a plain character: such a '%' is kept as it is rather than failing.
 */
String Decode(
    /* [in] */ const String& raw)
{
    if (raw.IsNull() || raw.IndexOf('%') < 0) {
        return raw;
    }

    Integer n = raw.GetLength();
    Array<Char> chars = raw.GetChars();
    Array<Char> out(n);

    if (out.IsNull()) {
        return String("");
    }
    Array<Byte> bytes(n);
    Integer outLen = 0;
    Integer i = 0;
    while (i < n) {
        if (chars[i] != '%') {
            out[outLen++] = chars[i];
            i++;
            continue;
        }
        // Collect the escaped octets that follow each other
        Integer byteCount = 0;
        while (i + 2 < n && chars[i] == '%' && IsHexDigit(chars[i + 1]) &&
               IsHexDigit(chars[i + 2])) {
            bytes[byteCount++] = (Byte)((HexValue(chars[i + 1]) << 4) | HexValue(chars[i + 2]));
            i += 3;
        }
        if (byteCount == 0) {
            // Not an escape pair: keep the '%' as it is
            out[outLen++] = '%';
            i++;
        } else {
            outLen = AppendUtf8(bytes, byteCount, out, outLen);
        }
    }
    return String(out, 0, outLen);
}

/**
 * The counterpart of the toLower() helper of java.net.URI. It is only ever
 * applied to the ASCII characters a scheme name or a host is made of.
 */
Char ToLower(Char c)
{
    if (c >= 'A' && c <= 'Z') {
        return c + ('a' - 'A');
    }
    return c;
}

/**
 * Compares two components the way the compare() helper of java.net.URI does:
 * an unset component sorts before any set one.
 */
Integer CompareStrings(
    /* [in] */ const String& s,
    /* [in] */ const String& t)
{
    if (s.IsNull() && t.IsNull()) {
        return 0;
    }
    if (s.IsNull()) {
        return -1;
    }
    if (t.IsNull()) {
        return +1;
    }
    return s.Compare(t);
}

/** The case insensitive counterpart of CompareStrings(). */
Integer CompareStringsIgnoreCase(
    /* [in] */ const String& s,
    /* [in] */ const String& t)
{
    if (s.IsNull() && t.IsNull()) {
        return 0;
    }
    if (s.IsNull()) {
        return -1;
    }
    if (t.IsNull()) {
        return +1;
    }
    Integer sn = s.GetLength();
    Integer tn = t.GetLength();
    Integer n = sn < tn ? sn : tn;
    for (Integer i = 0; i < n; i++) {
        Integer c = ToLower(s.GetChar(i)) - ToLower(t.GetChar(i));
        if (c != 0) {
            return c;
        }
    }
    return sn - tn;
}

/** The counterpart of the equal() helper of java.net.URI. */
Boolean EqualStrings(
    /* [in] */ const String& s,
    /* [in] */ const String& t)
{
    if (s.IsNull() && t.IsNull()) {
        return true;
    }
    if (s.IsNull() || t.IsNull()) {
        return false;
    }
    return s.Equals(t);
}

/** The counterpart of the equalIgnoringCase() helper of java.net.URI. */
Boolean EqualStringsIgnoreCase(
    /* [in] */ const String& s,
    /* [in] */ const String& t)
{
    if (s.IsNull() && t.IsNull()) {
        return true;
    }
    if (s.IsNull() || t.IsNull()) {
        return false;
    }
    return s.EqualsIgnoreCase(t);
}

/**
 * Tells whether the given path has to be normalized, and if so how many
 * segments it is made of. A negative result means the path is already
 * normal. The counterpart of needsNormalization() in java.net.URI.
 */
Integer NeedsNormalization(
    /* [in] */ const String& path)
{
    Boolean normal = true;
    Integer ns = 0;
    Integer end = path.GetLength() - 1;
    Integer p = 0;

    // Skip the initial slashes
    while (p <= end) {
        if (path.GetChar(p) != '/') {
            break;
        }
        p++;
    }
    if (p > 1) {
        normal = false;
    }

    // Scan the segments
    while (p <= end) {
        // Looking at "." or ".."?
        if (path.GetChar(p) == '.' &&
            ((p == end) || (path.GetChar(p + 1) == '/') ||
             (path.GetChar(p + 1) == '.' && ((p + 1 == end) || (path.GetChar(p + 2) == '/'))))) {
            normal = false;
        }
        ns++;

        // Find the beginning of the next segment
        while (p <= end) {
            Char c = path.GetChar(p);
            p++;
            if (c != '/') {
                continue;
            }
            // Skip the redundant slashes
            while (p <= end) {
                if (path.GetChar(p) != '/') {
                    break;
                }
                normal = false;
                p++;
            }
            break;
        }
    }

    return normal ? -1 : ns;
}

/**
 * Splits the given path into segments, replacing the slashes that end them
 * with NUL and recording where each segment starts. The path must be non
 * normal, its segment count being the one NeedsNormalization() reported.
 */
void SplitPath(
    /* [in] */ Array<Char>& path,
    /* [in] */ Array<Integer>& segs)
{
    Integer end = path.GetLength() - 1;
    Integer p = 0;
    Integer i = 0;

    // Skip the initial slashes
    while (p <= end) {
        if (path[p] != '/') {
            break;
        }
        path[p] = '\0';
        p++;
    }

    while (p <= end) {
        // Note the start of the segment
        segs[i++] = p++;

        // Find the beginning of the next segment
        while (p <= end) {
            Char c = path[p];
            p++;
            if (c != '/') {
                continue;
            }
            path[p - 1] = '\0';

            // Skip the redundant slashes
            while (p <= end) {
                if (path[p] != '/') {
                    break;
                }
                path[p] = '\0';
                p++;
            }
            break;
        }
    }
}

/**
 * Joins the segments of the given path according to the given segment index
 * array, ignoring the segments whose index has been set to -1 and inserting
 * the slashes back, and returns the length of the resulting path.
 */
Integer JoinPath(
    /* [in] */ Array<Char>& path,
    /* [in] */ const Array<Integer>& segs)
{
    Integer ns = segs.GetLength();
    Integer end = path.GetLength() - 1;
    Integer p = 0;

    if (path[p] == '\0') {
        // Restore the initial slash of an absolute path
        path[p] = '/';
        p++;
    }

    for (Integer i = 0; i < ns; i++) {
        Integer q = segs[i];
        if (q == -1) {
            // Ignore this segment
            continue;
        }
        if (p == q) {
            // Already at this segment, just skip to its end
            while (p <= end && path[p] != '\0') {
                p++;
            }
            if (p <= end) {
                // Preserve the trailing slash
                path[p] = '/';
                p++;
            }
        } else if (p < q) {
            // Copy q down to p
            while (q <= end && path[q] != '\0') {
                path[p] = path[q];
                p++;
                q++;
            }
            if (q <= end) {
                // Preserve the trailing slash
                path[p] = '/';
                p++;
            }
        }
    }

    return p;
}

/**
 * Removes the "." segments from the given path, along with every pair made
 * of a non ".." segment followed by a ".." one. A leading ".." is removed
 * too when removeLeading is set, which is what the RFC 3986 changes
 * java.net.URI carries require from the "abnormal" examples of RFC 2396.
 */
void RemoveDots(
    /* [in] */ Array<Char>& path,
    /* [in] */ Array<Integer>& segs,
    /* [in] */ Boolean removeLeading)
{
    Integer ns = segs.GetLength();
    Integer end = path.GetLength() - 1;

    for (Integer i = 0; i < ns; i++) {
        Integer dots = 0;  // Number of dots found (0, 1, or 2)

        // Find the next occurrence of "." or ".."
        do {
            Integer p = segs[i];
            if (path[p] == '.') {
                if (p == end) {
                    dots = 1;
                    break;
                } else if (path[p + 1] == '\0') {
                    dots = 1;
                    break;
                } else if (path[p + 1] == '.' && ((p + 1 == end) || (path[p + 2] == '\0'))) {
                    dots = 2;
                    break;
                }
            }
            i++;
        } while (i < ns);
        if (i > ns || dots == 0) {
            break;
        }

        if (dots == 1) {
            // Remove this occurrence of "."
            segs[i] = -1;
        } else {
            // If there is a preceding non ".." segment, remove both it and
            // this occurrence of ".."
            Integer j;
            for (j = i - 1; j >= 0; j--) {
                if (segs[j] != -1) {
                    break;
                }
            }
            if (j >= 0) {
                Integer q = segs[j];
                if (!(path[q] == '.' && path[q + 1] == '.' && path[q + 2] == '\0')) {
                    segs[i] = -1;
                    segs[j] = -1;
                }
            } else if (removeLeading) {
                segs[i] = -1;
            }
        }
    }
}

/**
 * Prepends a "." segment to a relative path whose first segment could be
 * read back as a scheme name, so that the normalized path cannot be
 * mistaken for an absolute URI.
 */
void MaybeAddLeadingDot(
    /* [in] */ Array<Char>& path,
    /* [in] */ Array<Integer>& segs)
{
    if (path[0] == '\0') {
        // The path is absolute
        return;
    }

    Integer ns = segs.GetLength();
    Integer f = 0;  // Index of the first segment
    while (f < ns) {
        if (segs[f] >= 0) {
            break;
        }
        f++;
    }
    if (f >= ns || f == 0) {
        // The path is empty, or the original first segment survived, in
        // which case no leading "." is needed
        return;
    }

    Integer p = segs[f];
    while (p < path.GetLength() && path[p] != ':' && path[p] != '\0') {
        p++;
    }
    if (p >= path.GetLength() || path[p] == '\0') {
        // No colon in the first segment, so no "." is needed
        return;
    }

    // The first segment is unused, a "." segment can be inserted there
    path[0] = '.';
    path[1] = '\0';
    segs[0] = 0;
}

/**
 * Returns the normal form of the given path, or the path itself when it is
 * already normal. A normal path has no empty segment, no "." segment and no
 * ".." segment preceded by a segment that is not "..", the trailing slash
 * being kept. The counterpart of normalize() in java.net.URI.
 */
String NormalizePath(
    /* [in] */ const String& ps,
    /* [in] */ Boolean removeLeading)
{
    // Does this path need normalization?
    Integer ns = NeedsNormalization(ps);  // Number of segments
    if (ns < 0) {
        // Nope, just return it
        return ps;
    }

    Array<Char> path = ps.GetChars();  // Path in char-array form
    Array<Integer> segs(ns);           // Segment-index array
    SplitPath(path, segs);
    RemoveDots(path, segs, removeLeading);
    MaybeAddLeadingDot(path, segs);
    String s(path, 0, JoinPath(path, segs));
    if (s.Equals(ps)) {
        // The string was already normalized
        return ps;
    }
    return s;
}

/** The counterpart of RFC 2396 5.2 (6), resolvePath() in java.net.URI. */
String ResolvePath(
    /* [in] */ const String& base,
    /* [in] */ const String& child)
{
    Integer i = base.LastIndexOf('/');
    Integer cn = child.GetLength();
    String path = String("");

    if (cn == 0) {
        // 5.2 (6a)
        if (i >= 0) {
            path = base.Substring(0, i + 1);
        }
    } else {
        String sb;
        // 5.2 (6a)
        if (i >= 0) {
            sb += base.Substring(0, i + 1);
        }
        // 5.2 (6b)
        sb += child;
        path = sb;
    }

    // 5.2 (6c-f)
    return NormalizePath(path, true);
}

}  // anonymous namespace

ECode CURI::Constructor(
    /* [in] */ const String& spec)
{
    UriParts parts;
    UriParser parser(spec, parts);

    ECode ec = parser.Parse(false);
    if (FAILED(ec)) {
        return ec;
    }

    mSpec = spec;
    // The components are kept raw, the way they were spelled, which is the
    // form the derivation operations copy from one URI to the next; the
    // accessors of IURI report them decoded
    mScheme = parts.scheme;
    mSchemeSpecificPart = parts.schemeSpecificPart;
    mAuthority = parts.authority;
    mUserInfo = parts.userInfo;
    mHost = parts.host;
    mPort = parts.port;
    mPath = parts.path;
    mQuery = parts.query;
    mFragment = parts.fragment;
    return NOERROR;
}

ECode CURI::GetAuthority(
    /* [out] */ String& authority)
{
    authority = Decode(mAuthority);
    return NOERROR;
}

ECode CURI::GetFragment(
    /* [out] */ String& fragment)
{
    fragment = Decode(mFragment);
    return NOERROR;
}

ECode CURI::GetHost(
    /* [out] */ String& host)
{
    // A host holds no escape, there is nothing to decode
    host = mHost;
    return NOERROR;
}

ECode CURI::GetPath(
    /* [out] */ String& path)
{
    path = Decode(mPath);
    return NOERROR;
}

ECode CURI::GetPort(
    /* [out] */ Integer& port)
{
    port = mPort;
    return NOERROR;
}

ECode CURI::GetQuery(
    /* [out] */ String& query)
{
    query = Decode(mQuery);
    return NOERROR;
}

ECode CURI::GetScheme(
    /* [out] */ String& scheme)
{
    scheme = mScheme;
    return NOERROR;
}

ECode CURI::GetSchemeSpecificPart(
    /* [out] */ String& schemeSpecificPart)
{
    schemeSpecificPart = Decode(mSchemeSpecificPart);
    return NOERROR;
}

ECode CURI::GetUserInfo(
    /* [out] */ String& userInfo)
{
    userInfo = Decode(mUserInfo);
    return NOERROR;
}

ECode CURI::IsAbsolute(
    /* [out] */ Boolean& absolute)
{
    absolute = !mScheme.IsNull();
    return NOERROR;
}

ECode CURI::IsOpaque(
    /* [out] */ Boolean& opaque)
{
    // A hierarchical URI is the one that carries a path
    opaque = mPath.IsNull();
    return NOERROR;
}

ECode CURI::ToString(
    /* [out] */ String& desc)
{
    if (!mSpec.IsNull()) {
        // The URI was built from a string, return it as it is
        desc = mSpec;
        return NOERROR;
    }

    // The URI was derived, rebuild its string the way defineString() does
    // in java.net.URI
    String sb = String("");
    if (!mScheme.IsNull()) {
        sb += mScheme;
        sb += ":";
    }
    if (mPath.IsNull()) {
        if (!mSchemeSpecificPart.IsNull()) {
            sb += mSchemeSpecificPart;
        }
    } else {
        if (!mHost.IsNull()) {
            sb += "//";
            if (!mUserInfo.IsNull()) {
                sb += mUserInfo;
                sb += "@";
            }
            Boolean needBrackets =
                (mHost.IndexOf(':') >= 0) && !mHost.StartsWith("[") && !mHost.EndsWith("]");
            if (needBrackets) {
                sb += "[";
            }
            sb += mHost;
            if (needBrackets) {
                sb += "]";
            }
            if (mPort != -1) {
                sb += ":";
                sb += String::Format("%d", mPort);
            }
        } else if (!mAuthority.IsNull()) {
            sb += "//";
            sb += mAuthority;
        }
        if (!mPath.IsNull()) {
            sb += mPath;
        }
        if (!mQuery.IsNull()) {
            sb += "?";
            sb += mQuery;
        }
    }
    if (!mFragment.IsNull()) {
        sb += "#";
        sb += mFragment;
    }
    desc = sb;
    return NOERROR;
}

ECode CURI::CompareTo(
    /* [in] */ IURI* that,
    /* [out] */ Integer& result)
{
    if (nullptr == that) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    CURI* other = static_cast<CURI*>(that);
    Integer c;

    if ((c = CompareStringsIgnoreCase(mScheme, other->mScheme)) != 0) {
        result = c;
        return NOERROR;
    }

    if (mPath.IsNull()) {
        // This URI is opaque
        if (other->mPath.IsNull()) {
            // Both are opaque, compare their scheme specific parts
            if ((c = CompareStrings(mSchemeSpecificPart, other->mSchemeSpecificPart)) != 0) {
                result = c;
                return NOERROR;
            }
            result = CompareStrings(mFragment, other->mFragment);
            return NOERROR;
        }
        result = +1;
        return NOERROR;
    } else if (other->mPath.IsNull()) {
        // That URI is opaque
        result = -1;
        return NOERROR;
    }

    // Both are hierarchical, compare their authorities
    if (!mHost.IsNull() && !other->mHost.IsNull()) {
        // Both carry a server based authority
        if ((c = CompareStrings(mUserInfo, other->mUserInfo)) != 0) {
            result = c;
            return NOERROR;
        }
        if ((c = CompareStringsIgnoreCase(mHost, other->mHost)) != 0) {
            result = c;
            return NOERROR;
        }
        if ((c = mPort - other->mPort) != 0) {
            result = c;
            return NOERROR;
        }
    } else {
        // Compare the raw authorities
        if ((c = CompareStrings(mAuthority, other->mAuthority)) != 0) {
            result = c;
            return NOERROR;
        }
    }

    if ((c = CompareStrings(mPath, other->mPath)) != 0) {
        result = c;
        return NOERROR;
    }
    if ((c = CompareStrings(mQuery, other->mQuery)) != 0) {
        result = c;
        return NOERROR;
    }
    result = CompareStrings(mFragment, other->mFragment);
    return NOERROR;
}

/**
 * The counterpart of the toUpper() helper of java.net.URI. It is only ever
 * applied to the hex digits of a percent escaped octet.
 */
Char ToUpper(Char c)
{
    if (c >= 'a' && c <= 'f') {
        return c - ('a' - 'A');
    }
    return c;
}

/**
 * The counterpart of the equal() helper of java.net.URI, which is what the
 * equals() of java.net.URI compares every component with: the same
 * characters, and a percent escaped octet written the same way whether its
 * two hex digits are upper case or lower case. Only the raw form is ever
 * compared - what comes out decoded is not what java compares.
 */
Boolean EqualRawParts(
    /* [in] */ const String& s,
    /* [in] */ const String& t)
{
    if (s.IsNull() && t.IsNull()) {
        return true;
    }
    if (s.IsNull() || t.IsNull()) {
        return false;
    }

    Integer n = s.GetLength();
    if (n != t.GetLength()) {
        return false;
    }
    if (s.IndexOf('%') < 0) {
        return s.Equals(t);
    }

    for (Integer i = 0; i < n;) {
        Char c = s.GetChar(i);
        Char d = t.GetChar(i);
        if (c != '%') {
            if (c != d) {
                return false;
            }
            i++;
            continue;
        }
        if (d != '%') {
            return false;
        }
        i++;
        if (ToLower(s.GetChar(i)) != ToLower(t.GetChar(i))) {
            return false;
        }
        i++;
        if (ToLower(s.GetChar(i)) != ToLower(t.GetChar(i))) {
            return false;
        }
        i++;
    }
    return true;
}

/**
 * The number java answers for a string: 31 times what there is so far, plus
 * the character. It is computed unsigned, because wrapping is the whole
 * point of it in java and wrapping a signed integer is not defined in C++.
 * What java holds as two char of a surrogate pair is hashed as those two.
 */
Integer HashOfAString(
    /* [in] */ const String& s)
{
    unsigned h = 0;
    Integer n = s.GetLength();
    for (Integer i = 0; i < n; i++) {
        Char c = s.GetChar(i);
        if (c < 0x10000) {
            h = 31u * h + static_cast<unsigned>(c);
        }
        else {
            unsigned u = static_cast<unsigned>(c) - 0x10000u;
            h = 31u * h + (0xD800u + (u >> 10));
            h = 31u * h + (0xDC00u + (u & 0x3FFu));
        }
    }
    return static_cast<Integer>(h);
}

/** hash * 127 + value, wrapped the way java wraps it. */
Integer HashWith(
    /* [in] */ Integer hash,
    /* [in] */ Integer value)
{
    return static_cast<Integer>(static_cast<unsigned>(hash) * 127u +
            static_cast<unsigned>(value));
}

/**
 * The counterpart of the hash() helper of java.net.URI. A component that
 * holds escapes is hashed with its hex digits in upper case, so that %2f and
 * %2F - two spellings java counts as the same thing - hash to the same
 * number.
 */
Integer HashOfAPart(
    /* [in] */ Integer hash,
    /* [in] */ const String& s)
{
    if (s.IsNull()) {
        return hash;
    }
    if (s.IndexOf('%') < 0) {
        return HashWith(hash, HashOfAString(s));
    }

    unsigned h = 0;
    Integer n = s.GetLength();
    for (Integer index = 0; index < n; index++) {
        Char ch = s.GetChar(index);
        h = 31u * h + static_cast<unsigned>(ch);
        if (ch == '%') {
            for (Integer i = index + 1; i < index + 3; i++) {
                h = 31u * h + static_cast<unsigned>(ToUpper(s.GetChar(i)));
            }
            index += 2;
        }
    }
    return HashWith(hash, static_cast<Integer>(h));
}

/** The counterpart of the hashIgnoringCase() helper of java.net.URI. */
Integer HashOfAPartIgnoringCase(
    /* [in] */ Integer hash,
    /* [in] */ const String& s)
{
    if (s.IsNull()) {
        return hash;
    }

    unsigned h = static_cast<unsigned>(hash);
    Integer n = s.GetLength();
    for (Integer i = 0; i < n; i++) {
        h = 31u * h + static_cast<unsigned>(ToLower(s.GetChar(i)));
    }
    return static_cast<Integer>(h);
}

ECode CURI::Equals(
    /* [in] */ IInterface* other,
    /* [out] */ Boolean& result)
{
    if (nullptr == other) {
        result = false;
        return NOERROR;
    }
    if (IObject::Probe(other) == (IObject*)this) {
        result = true;
        return NOERROR;
    }

    IURI* uri = IURI::Probe(other);
    if (nullptr == uri) {
        // Only another identifier can be the same identifier
        result = false;
        return NOERROR;
    }
    CURI* that = static_cast<CURI*>(uri);

    // One that names its thing without a path is never the same as one that
    // has a path to it
    if (mPath.IsNull() != that->mPath.IsNull()) {
        result = false;
        return NOERROR;
    }
    if (!EqualStringsIgnoreCase(mScheme, that->mScheme) ||
        !EqualRawParts(mFragment, that->mFragment)) {
        result = false;
        return NOERROR;
    }

    if (mPath.IsNull()) {
        result = EqualRawParts(mSchemeSpecificPart, that->mSchemeSpecificPart);
        return NOERROR;
    }

    if (!EqualRawParts(mPath, that->mPath) ||
        !EqualRawParts(mQuery, that->mQuery)) {
        result = false;
        return NOERROR;
    }

    if (!mHost.IsNull()) {
        // A server based authority: the machine without regard to case, the
        // port as it stands, and what went before the machine
        result = EqualRawParts(mUserInfo, that->mUserInfo) &&
                EqualStringsIgnoreCase(mHost, that->mHost) &&
                (mPort == that->mPort);
        return NOERROR;
    }

    if (!mAuthority.IsNull()) {
        // A registry based authority: the whole of it, as it was spelled
        result = EqualRawParts(mAuthority, that->mAuthority);
        return NOERROR;
    }
    result = that->mAuthority.IsNull();
    return NOERROR;
}

ECode CURI::GetHashCode(
    /* [out] */ Long& hash)
{
    Integer h = HashOfAPartIgnoringCase(0, mScheme);
    h = HashOfAPart(h, mFragment);

    if (mPath.IsNull()) {
        // One that names its thing without a path: the scheme specific part
        // is all there is to hash
        h = HashOfAPart(h, mSchemeSpecificPart);
    }
    else {
        h = HashOfAPart(h, mPath);
        h = HashOfAPart(h, mQuery);
        if (!mHost.IsNull()) {
            h = HashOfAPart(h, mUserInfo);
            h = HashOfAPartIgnoringCase(h, mHost);
            h = static_cast<Integer>(static_cast<unsigned>(h) +
                    1949u * static_cast<unsigned>(mPort));
        }
        else {
            h = HashOfAPart(h, mAuthority);
        }
    }

    hash = static_cast<Long>(h);
    return NOERROR;
}

ECode CURI::Normalize(
    /* [out] */ AutoPtr<IURI>& normalized)
{
    if (mPath.IsNull() || mPath.GetLength() == 0) {
        // An opaque URI, or a URI without a path, is already normal
        normalized = (IURI*)this;
        return NOERROR;
    }

    String np = NormalizePath(mPath, false);
    if (np.Equals(mPath)) {
        // The path is already normal, return this URI itself
        normalized = (IURI*)this;
        return NOERROR;
    }

    return MakeUri(mScheme, mAuthority, mUserInfo, mHost, mPort, np, mQuery, mFragment, normalized);
}

ECode CURI::Resolve(
    /* [in] */ IURI* that,
    /* [out] */ AutoPtr<IURI>& resolved)
{
    if (nullptr == that) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    CURI* child = static_cast<CURI*>(that);

    // An opaque URI cannot take part in a resolution, it is returned as it is
    if (child->mPath.IsNull() || mPath.IsNull()) {
        resolved = that;
        return NOERROR;
    }

    // 5.2 (2): A reference to the current document, a lone fragment
    if (child->mScheme.IsNull() && child->mAuthority.IsNull() && child->mPath.GetLength() == 0 &&
        !child->mFragment.IsNull() && child->mQuery.IsNull()) {
        // The very same fragment leaves this URI alone
        if (!mFragment.IsNull() && child->mFragment.Equals(mFragment)) {
            resolved = (IURI*)this;
            return NOERROR;
        }
        return MakeUri(mScheme, mAuthority, mUserInfo, mHost, mPort, mPath, mQuery,
                       child->mFragment, resolved);
    }

    // 5.2 (3): The child is absolute, use it as it is
    if (!child->mScheme.IsNull()) {
        resolved = that;
        return NOERROR;
    }

    // 5.2 (4): The authority of the result
    String authority;
    String userInfo;
    String host;
    Integer port = -1;
    String path;
    String query = child->mQuery;

    if (child->mAuthority.IsNull()) {
        authority = mAuthority;
        userInfo = mUserInfo;
        host = mHost;
        port = mPort;

        // 5.2 (5) and 5.2 (6): The path of the result
        if (child->mPath.GetLength() == 0) {
            // An additional path from the RFC 3986 RI: the query of the
            // child takes precedence, and the one of this URI is kept when
            // the child carries none
            path = mPath;
            query = !child->mQuery.IsNull() ? child->mQuery : mQuery;
        } else if (child->mPath.GetChar(0) == '/') {
            // Another additional path from the RFC 3986 RI: the dots have
            // to be removed from an absolute path too
            path = NormalizePath(child->mPath, true);
        } else {
            path = ResolvePath(mPath, child->mPath);
        }
    } else {
        authority = child->mAuthority;
        userInfo = child->mUserInfo;
        host = child->mHost;
        port = child->mPort;
        path = child->mPath;
    }

    // 5.2 (7): Assemble the result
    return MakeUri(mScheme, authority, userInfo, host, port, path, query, child->mFragment,
                   resolved);
}

ECode CURI::Relativize(
    /* [in] */ IURI* that,
    /* [out] */ AutoPtr<IURI>& relative)
{
    if (nullptr == that) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    CURI* child = static_cast<CURI*>(that);

    // An opaque URI cannot take part in a relativization
    if (child->mPath.IsNull() || mPath.IsNull()) {
        relative = that;
        return NOERROR;
    }

    // Both URIs have to share their scheme and authority
    if (!EqualStringsIgnoreCase(mScheme, child->mScheme) ||
        !EqualStrings(mAuthority, child->mAuthority)) {
        relative = that;
        return NOERROR;
    }

    String bp = NormalizePath(mPath, false);
    String cp = NormalizePath(child->mPath, false);
    if (!bp.Equals(cp)) {
        // Android-changed: the original OpenJdk implementation would append
        // a trailing slash to paths like "/a/b" before relativizing them,
        // which would relativize "/a/b/c" against "/a/b" to "/c". Here "b"
        // is assumed not to be a directory, and "/a/b/c" relativizes to
        // "/b/c" instead
        if (bp.IndexOf('/') != -1) {
            bp = bp.Substring(0, bp.LastIndexOf('/') + 1);
        }
        // A path with nothing in it is a prefix of every path, and that is
        // what java asks: "http://host" relativizes "http://host/a" to "/a".
        // A String asked whether it starts with nothing answers no, which is
        // not what a prefix is for, so an empty one is let through here.
        if (!(bp.IsEmpty() || cp.StartsWith(bp))) {
            // The child cannot be relativized against this URI
            relative = that;
            return NOERROR;
        }
    }

    String path = cp.Substring(bp.GetLength());
    return MakeUri(String(), String(), String(), String(), -1, path, child->mQuery,
                   child->mFragment, relative);
}

ECode CURI::MakeUri(
    /* [in] */ const String& scheme,
    /* [in] */ const String& authority,
    /* [in] */ const String& userInfo,
    /* [in] */ const String& host,
    /* [in] */ Integer port,
    /* [in] */ const String& path,
    /* [in] */ const String& query,
    /* [in] */ const String& fragment,
    /* [out] */ AutoPtr<IURI>& uri)
{
    AutoPtr<CURI> derived = new CURI();
    derived->mScheme = scheme;
    derived->mAuthority = authority;
    derived->mUserInfo = userInfo;
    derived->mHost = host;
    derived->mPort = port;
    derived->mPath = path;
    derived->mQuery = query;
    derived->mFragment = fragment;

    // Rebuild the scheme specific part from the components, the way
    // defineSchemeSpecificPart() does in java.net.URI. A derived URI is
    // always hierarchical, its opaque counterpart never gets built. The
    // whole string is left unset, ToString() rebuilds it on demand.
    String ssp = String("");
    if (!authority.IsNull()) {
        ssp += "//";
        ssp += authority;
    }
    if (!path.IsNull()) {
        ssp += path;
    }
    if (!query.IsNull()) {
        ssp += "?";
        ssp += query;
    }
    if (ssp.GetLength() > 0) {
        derived->mSchemeSpecificPart = ssp;
    }

    uri = (IURI*)derived.Get();
    return NOERROR;
}

}  // namespace net
}  // namespace como
