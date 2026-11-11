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

#include "como.net.CURI.h"
#include "como.net.IURI.h"
#include <gtest/gtest.h>

using namespace como;
using como::net::CURI;
using como::net::E_URI_SYNTAX_EXCEPTION;
using como::net::IID_IURI;
using como::net::IURI;

/**
 * The URIs of the constructor tests of
 * harmony-tests/src/test/java/org/apache/harmony/tests/java/net/URITest.java
 * that can be built with the single argument constructor.
 */
static const char* VALID_URIS[] = {
    "http://user%60%20info@host/a%20path?qu%60%20ery#fr%5E%20ag",
    "http://user%C3%9F%C2%A3info@host:80/a%E2%82%ACpath?qu%C2%A9%C2%AEery#fr%C3%A4%C3%A8g",
    "ascheme://user\xC3\x9F\xC2\xA3info@host:0/a\xE2\x82\xACpath?qu\xC2\xA9\xC2\xAE"
    "ery#fr\xC3\xA4\xC3\xA8g",
    "http://www.google.com",
    "http://www.google.com/",
    "http://www.google.com/search?q=cat",
    "http://www.google.com/search?q=cat#top",
    "http://www.google.com/search?q=cat#top/",
    "file:///foo/bar",
    "file:///c:/temp/calculate.pl?",
    "file:///foo/bar?quux=0",
    "http://joe@www.google.com:45/search?q=helpinfo#somefragment",
    "ftp://ftp.is.co.za/rfc/rfc1808.txt",
    "gopher://spinaltap.micro.umn.edu/00/Weather/California/Los%20Angeles",
    "http://www.math.uio.no/faq/compression-faq/part1.html",
    "mailto:mduerst@ifi.unizh.ch",
    "news:comp.infosystems.www.servers.unix",
    "telnet://melvyl.ucop.edu/",
    "http://reg:istry?query",
    "http://123.24.17.98/test",
    "http://www.google.com:80/test",
    "//relative",
    "/relative",
    "relative",
    "#fragment",
    "?query",
    "http://host",
    "http://host:80",
    "http://host:-8096/path/index.html",
    "http://user@host:80",
    "http://user@host",
    "http://joe@:80",
    "http://host/a%20path#frag",
    "http://host/a%E2%82%ACpath#frag",
    "http://host/a\xE2\x82\xACpath#frag",
    "http://host%20name/",
    "http://host\xC3\x9Fname/",
    "ht123-+tp://www.google.com:80/test",
    "http://[3ffe:2a00:100:7031::1]",
    "http://[3ffe:2a00:100:7031::1]:80",
    "http://user@[3ffe:2a00:100:7031::1]:80",
    "http://[3ffe:2a00:100:7031::1]/test",
    "http://user@[3ffe:2a00:100:7031::1]:80/test",
    "http://[3ffe:2a00:100:7031::1%eth0]/test",
    "//[3ffe:2a00:100:7031::1]",
    "http:///a",
    "",
};

/** The malformed URIs of the same test. */
static const char* INVALID_URIS[] = {
    "http:///a path#frag",
    "http://host/a[path#frag",
    "http://host/a%path#frag",
    "http://host/a%#frag",
    "http://host#a frag",
    "http://host/a#fr#ag",
    "http:///path#fr%ag",
    "http://host/path#frag%",
    "http://host/path?a query#frag",
    "http://host?query%ag",
    "http:///path?query%",
    "mailto:user^name@fklkf.com",
    "//",
    "ascheme://",
    "ascheme:",
    "a scheme://reg/",
    "1scheme://reg/",
    "asche\xC3\x9Fme:ssp",
    "asc%20heme:ssp",
    "%3",
    "http://us[]er@host/path?query#frag",
    "http://host name/path",
    "http://host^name#fragment",
    "telnet://us er@hostname/",
    "http://[ipv6address/apath#frag",
    "http://ipv6[address/apath#frag",
    "http://ipv6addr]ess/apath#frag",
    "http://ipv6address[]/apath#frag",
    "http://user@[3ffe:2x00:100:7031::1]:80/test",
    ":abc@mymail.com",
    "path[one",
    " ",
};

/**
 * Creates a CURI from the given spec, or returns a null pointer when the
 * spec is not a legal URI.
 */
static AutoPtr<IURI> NewURI(
    /* [in] */ const char* spec)
{
    AutoPtr<IURI> uri;
    ECode ec = CURI::New(String(spec), IID_IURI, (IInterface**)&uri);
    if (FAILED(ec)) {
        return nullptr;
    }
    return uri;
}

/** A component that has no value is compared as the empty string. */
static const char* Text(
    /* [in] */ const String& text)
{
    return text.IsNull() ? "" : text.string();
}

static String TextOf(
    /* [in] */ IURI* uri)
{
    String desc;
    uri->ToString(desc);
    return desc;
}

TEST(URITest, TestValidForms)
{
    Integer count = sizeof(VALID_URIS) / sizeof(VALID_URIS[0]);
    for (Integer i = 0; i < count; i++) {
        AutoPtr<IURI> uri = NewURI(VALID_URIS[i]);
        EXPECT_TRUE(uri != nullptr) << "spec: " << VALID_URIS[i];

        // ToString() always gives back the very same string
        if (uri != nullptr) {
            EXPECT_STREQ(VALID_URIS[i], Text(TextOf(uri)));
        }
    }
}

TEST(URITest, TestInvalidForms)
{
    Integer count = sizeof(INVALID_URIS) / sizeof(INVALID_URIS[0]);
    for (Integer i = 0; i < count; i++) {
        AutoPtr<IURI> uri;
        ECode ec = CURI::New(String(INVALID_URIS[i]), IID_IURI, (IInterface**)&uri);
        EXPECT_EQ(E_URI_SYNTAX_EXCEPTION, ec) << "spec: " << INVALID_URIS[i];
    }
}

TEST(URITest, TestComponents)
{
    AutoPtr<IURI> uri = NewURI(
            "http://user@www.google.com:45/search?q=helpinfo#somefragment");
    ASSERT_TRUE(uri != nullptr);

    String text;
    Integer port = 0;
    Boolean flag = false;

    EXPECT_EQ(NOERROR, uri->GetScheme(text));
    EXPECT_STREQ("http", Text(text));
    EXPECT_EQ(NOERROR, uri->GetAuthority(text));
    EXPECT_STREQ("user@www.google.com:45", Text(text));
    EXPECT_EQ(NOERROR, uri->GetUserInfo(text));
    EXPECT_STREQ("user", Text(text));
    EXPECT_EQ(NOERROR, uri->GetHost(text));
    EXPECT_STREQ("www.google.com", Text(text));
    EXPECT_EQ(NOERROR, uri->GetPort(port));
    EXPECT_EQ(45, port);
    EXPECT_EQ(NOERROR, uri->GetPath(text));
    EXPECT_STREQ("/search", Text(text));
    EXPECT_EQ(NOERROR, uri->GetQuery(text));
    EXPECT_STREQ("q=helpinfo", Text(text));
    EXPECT_EQ(NOERROR, uri->GetFragment(text));
    EXPECT_STREQ("somefragment", Text(text));
    EXPECT_EQ(NOERROR, uri->GetSchemeSpecificPart(text));
    EXPECT_STREQ("//user@www.google.com:45/search?q=helpinfo", Text(text));

    EXPECT_EQ(NOERROR, uri->IsAbsolute(flag));
    EXPECT_TRUE(flag);
    EXPECT_EQ(NOERROR, uri->IsOpaque(flag));
    EXPECT_FALSE(flag);
}

TEST(URITest, TestAuthorityVariants)
{
    String text;
    Integer port = 0;

    // A port that is not there is reported as -1
    AutoPtr<IURI> uri = NewURI("http://user@host");
    ASSERT_TRUE(uri != nullptr);
    EXPECT_EQ(NOERROR, uri->GetUserInfo(text));
    EXPECT_STREQ("user", Text(text));
    EXPECT_EQ(NOERROR, uri->GetHost(text));
    EXPECT_STREQ("host", Text(text));
    EXPECT_EQ(NOERROR, uri->GetPort(port));
    EXPECT_EQ(-1, port);
    // "http://user@host" has an empty path, not an undefined one
    EXPECT_EQ(NOERROR, uri->GetPath(text));
    EXPECT_FALSE(text.IsNull());
    EXPECT_STREQ("", Text(text));

    // A malformed hostname makes the authority registry based: there is no
    // host and no port then, and the whole authority is reported instead
    uri = NewURI("http://reg:istry?query");
    ASSERT_TRUE(uri != nullptr);
    EXPECT_EQ(NOERROR, uri->GetAuthority(text));
    EXPECT_STREQ("reg:istry", Text(text));
    EXPECT_EQ(NOERROR, uri->GetHost(text));
    EXPECT_TRUE(text.IsNull());
    EXPECT_EQ(NOERROR, uri->GetPort(port));
    EXPECT_EQ(-1, port);
    EXPECT_EQ(NOERROR, uri->GetPath(text));
    EXPECT_STREQ("", Text(text));
    EXPECT_EQ(NOERROR, uri->GetQuery(text));
    EXPECT_STREQ("query", Text(text));
    EXPECT_EQ(NOERROR, uri->GetFragment(text));
    EXPECT_TRUE(text.IsNull());

    uri = NewURI("http://host:-8096/path/index.html");
    ASSERT_TRUE(uri != nullptr);
    EXPECT_EQ(NOERROR, uri->GetAuthority(text));
    EXPECT_STREQ("host:-8096", Text(text));
    EXPECT_EQ(NOERROR, uri->GetHost(text));
    EXPECT_TRUE(text.IsNull());
    EXPECT_EQ(NOERROR, uri->GetPort(port));
    EXPECT_EQ(-1, port);
    EXPECT_EQ(NOERROR, uri->GetPath(text));
    EXPECT_STREQ("/path/index.html", Text(text));

    // An empty authority is allowed in front of a non empty path, and it is
    // reported as undefined, exactly as java.net.URI does
    uri = NewURI("file:///foo/bar");
    ASSERT_TRUE(uri != nullptr);
    EXPECT_EQ(NOERROR, uri->GetAuthority(text));
    EXPECT_TRUE(text.IsNull());
    EXPECT_EQ(NOERROR, uri->GetPath(text));
    EXPECT_STREQ("/foo/bar", Text(text));

    // An IPv6 literal keeps its brackets in the host
    uri = NewURI("http://user@[3ffe:2a00:100:7031::1]:80/test");
    ASSERT_TRUE(uri != nullptr);
    EXPECT_EQ(NOERROR, uri->GetAuthority(text));
    EXPECT_STREQ("user@[3ffe:2a00:100:7031::1]:80", Text(text));
    EXPECT_EQ(NOERROR, uri->GetUserInfo(text));
    EXPECT_STREQ("user", Text(text));
    EXPECT_EQ(NOERROR, uri->GetHost(text));
    EXPECT_STREQ("[3ffe:2a00:100:7031::1]", Text(text));
    EXPECT_EQ(NOERROR, uri->GetPort(port));
    EXPECT_EQ(80, port);
    EXPECT_EQ(NOERROR, uri->GetPath(text));
    EXPECT_STREQ("/test", Text(text));

    // The '%' of the scope id of an IPv6 address is a plain character
    uri = NewURI("http://[3ffe:2a00:100:7031::1%eth0]/test");
    ASSERT_TRUE(uri != nullptr);
    EXPECT_EQ(NOERROR, uri->GetHost(text));
    EXPECT_STREQ("[3ffe:2a00:100:7031::1%eth0]", Text(text));
    EXPECT_EQ(NOERROR, uri->GetPath(text));
    EXPECT_STREQ("/test", Text(text));
}

TEST(URITest, TestRelativeForms)
{
    String text;
    Boolean flag = false;

    AutoPtr<IURI> uri = NewURI("relative");
    ASSERT_TRUE(uri != nullptr);
    EXPECT_EQ(NOERROR, uri->GetScheme(text));
    EXPECT_TRUE(text.IsNull());
    EXPECT_EQ(NOERROR, uri->GetAuthority(text));
    EXPECT_TRUE(text.IsNull());
    EXPECT_EQ(NOERROR, uri->GetPath(text));
    EXPECT_STREQ("relative", Text(text));
    EXPECT_EQ(NOERROR, uri->IsAbsolute(flag));
    EXPECT_FALSE(flag);
    EXPECT_EQ(NOERROR, uri->IsOpaque(flag));
    EXPECT_FALSE(flag);

    uri = NewURI("//relative");
    ASSERT_TRUE(uri != nullptr);
    EXPECT_EQ(NOERROR, uri->GetScheme(text));
    EXPECT_TRUE(text.IsNull());
    EXPECT_EQ(NOERROR, uri->GetAuthority(text));
    EXPECT_STREQ("relative", Text(text));
    EXPECT_EQ(NOERROR, uri->GetHost(text));
    EXPECT_STREQ("relative", Text(text));
    EXPECT_EQ(NOERROR, uri->GetPath(text));
    EXPECT_STREQ("", Text(text));

    uri = NewURI("#fragment");
    ASSERT_TRUE(uri != nullptr);
    EXPECT_EQ(NOERROR, uri->GetScheme(text));
    EXPECT_TRUE(text.IsNull());
    EXPECT_EQ(NOERROR, uri->GetPath(text));
    EXPECT_STREQ("", Text(text));
    EXPECT_EQ(NOERROR, uri->GetFragment(text));
    EXPECT_STREQ("fragment", Text(text));

    uri = NewURI("?query");
    ASSERT_TRUE(uri != nullptr);
    EXPECT_EQ(NOERROR, uri->GetPath(text));
    EXPECT_STREQ("", Text(text));
    EXPECT_EQ(NOERROR, uri->GetQuery(text));
    EXPECT_STREQ("query", Text(text));
}

TEST(URITest, TestOpaqueForms)
{
    String text;
    Boolean flag = false;

    AutoPtr<IURI> uri = NewURI("mailto:mduerst@ifi.unizh.ch");
    ASSERT_TRUE(uri != nullptr);
    EXPECT_EQ(NOERROR, uri->GetScheme(text));
    EXPECT_STREQ("mailto", Text(text));
    EXPECT_EQ(NOERROR, uri->GetSchemeSpecificPart(text));
    EXPECT_STREQ("mduerst@ifi.unizh.ch", Text(text));
    EXPECT_EQ(NOERROR, uri->GetAuthority(text));
    EXPECT_TRUE(text.IsNull());
    EXPECT_EQ(NOERROR, uri->GetPath(text));
    EXPECT_TRUE(text.IsNull());
    EXPECT_EQ(NOERROR, uri->IsAbsolute(flag));
    EXPECT_TRUE(flag);
    EXPECT_EQ(NOERROR, uri->IsOpaque(flag));
    EXPECT_TRUE(flag);

    uri = NewURI("news:comp.infosystems.www.servers.unix");
    ASSERT_TRUE(uri != nullptr);
    EXPECT_EQ(NOERROR, uri->IsAbsolute(flag));
    EXPECT_TRUE(flag);
    EXPECT_EQ(NOERROR, uri->IsOpaque(flag));
    EXPECT_TRUE(flag);

    uri = NewURI("http://host");
    ASSERT_TRUE(uri != nullptr);
    EXPECT_EQ(NOERROR, uri->IsAbsolute(flag));
    EXPECT_TRUE(flag);
    EXPECT_EQ(NOERROR, uri->IsOpaque(flag));
    EXPECT_FALSE(flag);
}

TEST(URITest, TestEscapedOctets)
{
    String text;

    // Every sequence of escaped octets stands for a UTF-8 encoded character,
    // so the escaped and the literal spellings report the same components
    AutoPtr<IURI> escaped = NewURI("http://host/a%E2%82%ACpath#frag");
    ASSERT_TRUE(escaped != nullptr);
    AutoPtr<IURI> literal = NewURI("http://host/a\xE2\x82\xACpath#frag");
    ASSERT_TRUE(literal != nullptr);

    EXPECT_EQ(NOERROR, escaped->GetPath(text));
    EXPECT_STREQ("/a\xE2\x82\xACpath", Text(text));
    EXPECT_EQ(NOERROR, escaped->GetHost(text));
    EXPECT_STREQ("host", Text(text));

    EXPECT_EQ(NOERROR, literal->GetPath(text));
    EXPECT_STREQ("/a\xE2\x82\xACpath", Text(text));

    // An authority that carries escapes cannot be a server based one
    AutoPtr<IURI> uri = NewURI("http://user%60%20info@host/a%20path?qu%60%20ery#fr%5E%20ag");
    ASSERT_TRUE(uri != nullptr);
    EXPECT_EQ(NOERROR, uri->GetAuthority(text));
    EXPECT_STREQ("user` info@host", Text(text));
    EXPECT_EQ(NOERROR, uri->GetHost(text));
    EXPECT_STREQ("host", Text(text));
    EXPECT_EQ(NOERROR, uri->GetPath(text));
    EXPECT_STREQ("/a path", Text(text));
    EXPECT_EQ(NOERROR, uri->GetQuery(text));
    EXPECT_STREQ("qu` ery", Text(text));
    EXPECT_EQ(NOERROR, uri->GetFragment(text));
    EXPECT_STREQ("fr^ ag", Text(text));

    // A host that holds escaped octets cannot be a server based authority
    // either, so the authority is registry based
    uri = NewURI("http://host%20name/");
    ASSERT_TRUE(uri != nullptr);
    EXPECT_EQ(NOERROR, uri->GetAuthority(text));
    EXPECT_STREQ("host name", Text(text));
    EXPECT_EQ(NOERROR, uri->GetPath(text));
    EXPECT_STREQ("/", Text(text));

    uri = NewURI("http://host%C3%9Fname/");
    ASSERT_TRUE(uri != nullptr);
    EXPECT_EQ(NOERROR, uri->GetAuthority(text));
    EXPECT_STREQ("host\xC3\x9Fname", Text(text));
}

TEST(URITest, TestIPv4Address)
{
    String text;
    Integer port = 0;

    AutoPtr<IURI> uri = NewURI("http://123.24.17.98/test");
    ASSERT_TRUE(uri != nullptr);
    EXPECT_EQ(NOERROR, uri->GetAuthority(text));
    EXPECT_STREQ("123.24.17.98", Text(text));
    EXPECT_EQ(NOERROR, uri->GetHost(text));
    EXPECT_STREQ("123.24.17.98", Text(text));
    EXPECT_EQ(NOERROR, uri->GetPort(port));
    EXPECT_EQ(-1, port);
    EXPECT_EQ(NOERROR, uri->GetPath(text));
    EXPECT_STREQ("/test", Text(text));

    // An octet that does not fit in a byte is not an IPv4 address, so the
    // authority does not parse as a server based one. It is a legal
    // registry name though, so it is reported as a registry based authority
    // that carries neither a host nor a port, exactly as java.net.URI does
    uri = NewURI("http://256.24.17.98/test");
    ASSERT_TRUE(uri != nullptr);
    EXPECT_EQ(NOERROR, uri->GetAuthority(text));
    EXPECT_STREQ("256.24.17.98", Text(text));
    EXPECT_EQ(NOERROR, uri->GetHost(text));
    EXPECT_TRUE(text.IsNull());
    EXPECT_EQ(NOERROR, uri->GetPort(port));
    EXPECT_EQ(-1, port);
    EXPECT_EQ(NOERROR, uri->GetPath(text));
    EXPECT_STREQ("/test", Text(text));

    // Neither is a truncated one
    uri = NewURI("http://12.24.17./test");
    ASSERT_TRUE(uri != nullptr);
    EXPECT_EQ(NOERROR, uri->GetAuthority(text));
    EXPECT_STREQ("12.24.17.", Text(text));
    EXPECT_EQ(NOERROR, uri->GetHost(text));
    EXPECT_TRUE(text.IsNull());
}

TEST(URITest, TestEmpty)
{
    AutoPtr<IURI> uri = NewURI("");
    ASSERT_TRUE(uri != nullptr);

    String text;
    Boolean flag = false;
    EXPECT_EQ(NOERROR, uri->GetScheme(text));
    EXPECT_TRUE(text.IsNull());
    EXPECT_EQ(NOERROR, uri->GetAuthority(text));
    EXPECT_TRUE(text.IsNull());
    EXPECT_EQ(NOERROR, uri->GetPath(text));
    EXPECT_FALSE(text.IsNull());
    EXPECT_STREQ("", Text(text));
    EXPECT_EQ(NOERROR, uri->IsAbsolute(flag));
    EXPECT_FALSE(flag);
    EXPECT_EQ(NOERROR, uri->IsOpaque(flag));
    EXPECT_FALSE(flag);
}

TEST(URITest, TestNormalize)
{
    struct NormalCase {
        const char* spec;
        const char* normal;
    };
    static const NormalCase cases[] = {
        { "http://host/../a/./b//c/.",  "http://host/../a/b/c/" },
        { "http://a/b/c/./../../g",     "http://a/g" },
        { "http://host/a/b/../../../x", "http://host/../x" },
        { "http://host/../../a",        "http://host/../../a" },
        { "a/./b/../c",                 "a/c" },
        { "http://host/",               "http://host/" },
        { "http://host/a/./b/../b/./c", "http://host/a/b/c" },
        { "//host/a/../b",              "//host/b" },
        { "./a/./b",                    "a/b" },
    };

    Integer count = sizeof(cases) / sizeof(cases[0]);
    for (Integer i = 0; i < count; i++) {
        AutoPtr<IURI> uri = NewURI(cases[i].spec);
        ASSERT_TRUE(uri != nullptr) << "spec: " << cases[i].spec;

        AutoPtr<IURI> normalized;
        EXPECT_EQ(NOERROR, uri->Normalize(normalized));
        ASSERT_TRUE(normalized != nullptr) << "spec: " << cases[i].spec;
        EXPECT_STREQ(cases[i].normal, Text(TextOf(normalized)))
                << "spec: " << cases[i].spec;
    }
}

TEST(URITest, TestResolve)
{
    AutoPtr<IURI> base = NewURI("http://a/b/c/d;p?q");
    ASSERT_TRUE(base != nullptr);

    // The "normal" and "abnormal" examples of RFC 2396 section 5.4, as the
    // implementation of java.net.URI amended by the RFC 3986 RI resolves them
    struct ResolveCase {
        const char* ref;
        const char* resolved;
    };
    static const ResolveCase cases[] = {
        { "g",             "http://a/b/c/g" },
        { "./g",           "http://a/b/c/g" },
        { "g/",            "http://a/b/c/g/" },
        { "/g",            "http://a/g" },
        { "//g",           "http://g" },
        { "?y",            "http://a/b/c/d;p?y" },
        { "g?y",           "http://a/b/c/g?y" },
        { "#s",            "http://a/b/c/d;p?q#s" },
        { "g#s",           "http://a/b/c/g#s" },
        { "g?y#s",         "http://a/b/c/g?y#s" },
        { ";x",            "http://a/b/c/;x" },
        { "g;x",           "http://a/b/c/g;x" },
        { "g;x?y#s",       "http://a/b/c/g;x?y#s" },
        { "",              "http://a/b/c/d;p?q" },
        { ".",             "http://a/b/c/" },
        { "./",            "http://a/b/c/" },
        { "..",            "http://a/b/" },
        { "../",           "http://a/b/" },
        { "../g",          "http://a/b/g" },
        { "../..",         "http://a/" },
        { "../../",        "http://a/" },
        { "../../g",       "http://a/g" },
        { "../../../g",    "http://a/g" },
        { "../../../../g", "http://a/g" },
        { "/./g",          "http://a/g" },
        { "/../g",         "http://a/g" },
        { "g.",            "http://a/b/c/g." },
        { ".g",            "http://a/b/c/.g" },
        { "g..",           "http://a/b/c/g.." },
        { "..g",           "http://a/b/c/..g" },
        { "./../g",        "http://a/b/g" },
        { "./g/.",         "http://a/b/c/g/" },
        { "g/./h",         "http://a/b/c/g/h" },
        { "g/../h",        "http://a/b/c/h" },
        { "g;x=1/./y",     "http://a/b/c/g;x=1/y" },
        { "g;x=1/../y",    "http://a/b/c/y" },
    };

    Integer count = sizeof(cases) / sizeof(cases[0]);
    for (Integer i = 0; i < count; i++) {
        AutoPtr<IURI> child = NewURI(cases[i].ref);
        ASSERT_TRUE(child != nullptr) << "ref: " << cases[i].ref;

        AutoPtr<IURI> resolved;
        EXPECT_EQ(NOERROR, base->Resolve(child, resolved));
        ASSERT_TRUE(resolved != nullptr) << "ref: " << cases[i].ref;
        EXPECT_STREQ(cases[i].resolved, Text(TextOf(resolved)))
                << "ref: " << cases[i].ref;
    }

    // A relative base yields a relative result
    AutoPtr<IURI> rel = NewURI("a/b/c");
    ASSERT_TRUE(rel != nullptr);

    AutoPtr<IURI> resolved;
    EXPECT_EQ(NOERROR, rel->Resolve(NewURI("d"), resolved));
    EXPECT_STREQ("a/b/d", Text(TextOf(resolved)));
    EXPECT_EQ(NOERROR, rel->Resolve(NewURI("/d"), resolved));
    EXPECT_STREQ("/d", Text(TextOf(resolved)));
    EXPECT_EQ(NOERROR, rel->Resolve(NewURI("?q"), resolved));
    EXPECT_STREQ("a/b/c?q", Text(TextOf(resolved)));
    EXPECT_EQ(NOERROR, rel->Resolve(NewURI("#f"), resolved));
    EXPECT_STREQ("a/b/c#f", Text(TextOf(resolved)));
}

TEST(URITest, TestRelativize)
{
    struct RelativizeCase {
        const char* base;
        const char* child;
        const char* relative;
    };
    static const RelativizeCase cases[] = {
        { "http://host/a/b/c", "http://host/a/b/d",   "d" },
        { "http://host/a/",    "http://host/a/b",     "b" },
        { "http://host/a/b",   "http://host/a/b",     "" },
        { "http://host/a/b/",  "http://host/a/b/c",   "c" },
        { "http://host/a/b",   "http://host/a/bc",    "bc" },
        { "http://host/x",     "http://other/y",      "http://other/y" },
        { "http://host/a/b/c", "http://host/a/b/d/e", "d/e" },
        { "mailto:a@b",        "mailto:c@d",          "mailto:c@d" },
    };

    Integer count = sizeof(cases) / sizeof(cases[0]);
    for (Integer i = 0; i < count; i++) {
        AutoPtr<IURI> base = NewURI(cases[i].base);
        AutoPtr<IURI> child = NewURI(cases[i].child);
        ASSERT_TRUE(base != nullptr && child != nullptr) << "case: " << i;

        AutoPtr<IURI> relative;
        EXPECT_EQ(NOERROR, base->Relativize(child, relative));
        ASSERT_TRUE(relative != nullptr) << "case: " << i;
        EXPECT_STREQ(cases[i].relative, Text(TextOf(relative)))
                << "base: " << cases[i].base << ", child: " << cases[i].child;
    }
}

TEST(URITest, TestCompareTo)
{
    static const char* specs[] = {
        "http://host/a",
        "http://host/b",
        "http://host/a#x",
        "mailto:a@b",
        "http://HOst/a",
        "http://host:80/a",
        "http://host/a?q",
    };
    // The sign of what java.net.URI.compareTo returns for each pair
    static const Integer expected[7][7] = {
        {  0, -1, -1, -1,  0, -1, -1 },
        {  1,  0,  1, -1,  1, -1,  1 },
        {  1, -1,  0, -1,  1, -1, -1 },
        {  1,  1,  1,  0,  1,  1,  1 },
        {  0, -1, -1, -1,  0, -1, -1 },
        {  1,  1,  1, -1,  1,  0,  1 },
        {  1, -1,  1, -1,  1, -1,  0 },
    };

    Integer count = sizeof(specs) / sizeof(specs[0]);
    for (Integer i = 0; i < count; i++) {
        for (Integer j = 0; j < count; j++) {
            AutoPtr<IURI> left = NewURI(specs[i]);
            AutoPtr<IURI> right = NewURI(specs[j]);
            ASSERT_TRUE(left != nullptr && right != nullptr);

            Integer result = 0;
            EXPECT_EQ(NOERROR, left->CompareTo(right, result));
            Integer sign = result < 0 ? -1 : (result > 0 ? 1 : 0);
            EXPECT_EQ(expected[i][j], sign)
                    << "cmp(" << specs[i] << ", " << specs[j] << ")";
        }
    }
}

//--------------------------------------------------------------------------
// What a JDK answered, printed by /home/xilong/hd8t/tmp/jprobe/U15.java on
// this machine: every component of every kind of identifier, the specs a JDK
// refuses, the normal form of every path, what every reference comes to when
// it is resolved against every kind of base, what is left when one identifier
// is set against another, the order of every pair, and which two are the same
// identifier. (harmony's URITest: test_getAuthority, test_getFragment,
// test_getHost, test_getPath, test_getPort, test_getQuery, test_getScheme,
// test_getSchemeSpecificPart, test_getUserInfo, test_isAbsolute,
// test_isOpaque, test_toString, test_normalize, test_resolve,
// test_relativize, test_compareTo, test_equalsLjava_lang_Object and
// test_hashCode.)
//
// A component the JDK answers a null handle for is written as nullptr, which
// is not the same thing as one that is there and empty: java.net.URI tells
// the two apart and so does this file.
//--------------------------------------------------------------------------

/**
 * Compares one component with what the JDK answered for it.
 */
static void ExpectWhatAJDKAnswered(
    /* [in] */ const char* expected,
    /* [in] */ const String& got,
    /* [in] */ const char* what,
    /* [in] */ const char* spec)
{
    if (expected == nullptr) {
        EXPECT_TRUE(got.IsNull()) << what << " of " << spec;
    }
    else {
        EXPECT_STREQ(expected, got.IsNull() ? "" : got.string())
                << what << " of " << spec;
    }
}

static AutoPtr<IURI> NewUriOrDie(
    /* [in] */ const char* spec)
{
    AutoPtr<IURI> uri = NewURI(spec);
    EXPECT_TRUE(uri != nullptr) << "spec: " << spec;
    return uri;
}

/**
 * Every component of every kind of identifier.
 */
TEST(URITest, EveryComponentOfEveryKindOfIdentifier)
{
    struct Case {
        const char* mSpec;
        const char* mScheme;
        const char* mSchemeSpecificPart;
        const char* mAuthority;
        const char* mUserInfo;
        const char* mHost;
        Integer mPort;
        const char* mPath;
        const char* mQuery;
        const char* mFragment;
        Boolean mAbsolute;
        Boolean mOpaque;
    };
    static const Case CASES[] = {
        { "", nullptr, "", nullptr, nullptr, nullptr, -1, "", nullptr, nullptr, false, false },
        { "#", nullptr, "", nullptr, nullptr, nullptr, -1, "", nullptr, "", false, false },
        { "#fragment", nullptr, "", nullptr, nullptr, nullptr, -1, "", nullptr, "fragment", false, false },
        { "?", nullptr, "?", nullptr, nullptr, nullptr, -1, "", "", nullptr, false, false },
        { "?query", nullptr, "?query", nullptr, nullptr, nullptr, -1, "", "query", nullptr, false, false },
        { "///", nullptr, "///", nullptr, nullptr, nullptr, -1, "/", nullptr, nullptr, false, false },
        { "/relative", nullptr, "/relative", nullptr, nullptr, nullptr, -1, "/relative", nullptr, nullptr, false, false },
        { "//relative", nullptr, "//relative", "relative", nullptr, "relative", -1, "", nullptr, nullptr, false, false },
        { "relative", nullptr, "relative", nullptr, nullptr, nullptr, -1, "relative", nullptr, nullptr, false, false },
        { "a/b/c", nullptr, "a/b/c", nullptr, nullptr, nullptr, -1, "a/b/c", nullptr, nullptr, false, false },
        { "a?b#c", nullptr, "a?b", nullptr, nullptr, nullptr, -1, "a", "b", "c", false, false },
        { "http://host", "http", "//host", "host", nullptr, "host", -1, "", nullptr, nullptr, true, false },
        { "http://host/", "http", "//host/", "host", nullptr, "host", -1, "/", nullptr, nullptr, true, false },
        { "http://host/a", "http", "//host/a", "host", nullptr, "host", -1, "/a", nullptr, nullptr, true, false },
        { "http://HOST/A", "http", "//HOST/A", "HOST", nullptr, "HOST", -1, "/A", nullptr, nullptr, true, false },
        { "http://host/a?q", "http", "//host/a?q", "host", nullptr, "host", -1, "/a", "q", nullptr, true, false },
        { "http://host/a#f", "http", "//host/a", "host", nullptr, "host", -1, "/a", nullptr, "f", true, false },
        { "http://host/a?", "http", "//host/a?", "host", nullptr, "host", -1, "/a", "", nullptr, true, false },
        { "http://host/a#", "http", "//host/a", "host", nullptr, "host", -1, "/a", nullptr, "", true, false },
        { "http://host:/a", "http", "//host:/a", "host:", nullptr, "host", -1, "/a", nullptr, nullptr, true, false },
        { "http://host:0/a", "http", "//host:0/a", "host:0", nullptr, "host", 0, "/a", nullptr, nullptr, true, false },
        { "http://host:45/a", "http", "//host:45/a", "host:45", nullptr, "host", 45, "/a", nullptr, nullptr, true, false },
        { "http://host:65535/a", "http", "//host:65535/a", "host:65535", nullptr, "host", 65535, "/a", nullptr, nullptr, true, false },
        { "http://user@host/a", "http", "//user@host/a", "user@host", "user", "host", -1, "/a", nullptr, nullptr, true, false },
        { "http://user:pass@host/a", "http", "//user:pass@host/a", "user:pass@host", "user:pass", "host", -1, "/a", nullptr, nullptr, true, false },
        { "http://user%60%20info@host/a%20path?qu%60%20ery#fr%5E%20ag", "http", "//user` info@host/a path?qu` ery", "user` info@host", "user` info", "host", -1, "/a path", "qu` ery", "fr^ ag", true, false },
        { "http://host/a%2Fb", "http", "//host/a/b", "host", nullptr, "host", -1, "/a/b", nullptr, nullptr, true, false },
        { "http://host/a?b=%2F", "http", "//host/a?b=/", "host", nullptr, "host", -1, "/a", "b=/", nullptr, true, false },
        { "http://host/%2E%2E/b", "http", "//host/../b", "host", nullptr, "host", -1, "/../b", nullptr, nullptr, true, false },
        { "http://host/%2E/b", "http", "//host/./b", "host", nullptr, "host", -1, "/./b", nullptr, nullptr, true, false },
        { "http://host/%41", "http", "//host/A", "host", nullptr, "host", -1, "/A", nullptr, nullptr, true, false },
        { "http://host/aA", "http", "//host/aA", "host", nullptr, "host", -1, "/aA", nullptr, nullptr, true, false },
        { "http://1.2.3.4:80/", "http", "//1.2.3.4:80/", "1.2.3.4:80", nullptr, "1.2.3.4", 80, "/", nullptr, nullptr, true, false },
        { "http://123.24.17.98/test", "http", "//123.24.17.98/test", "123.24.17.98", nullptr, "123.24.17.98", -1, "/test", nullptr, nullptr, true, false },
        { "http://[::1]/", "http", "//[::1]/", "[::1]", nullptr, "[::1]", -1, "/", nullptr, nullptr, true, false },
        { "http://[::1]:80/", "http", "//[::1]:80/", "[::1]:80", nullptr, "[::1]", 80, "/", nullptr, nullptr, true, false },
        { "http://[fe80::a]/x", "http", "//[fe80::a]/x", "[fe80::a]", nullptr, "[fe80::a]", -1, "/x", nullptr, nullptr, true, false },
        { "http://reg:istry?query", "http", "//reg:istry?query", "reg:istry", nullptr, nullptr, -1, "", "query", nullptr, true, false },
        { "//reg:istry?query", nullptr, "//reg:istry?query", "reg:istry", nullptr, nullptr, -1, "", "query", nullptr, false, false },
        { "foo:bar", "foo", "bar", nullptr, nullptr, nullptr, -1, nullptr, nullptr, nullptr, true, true },
        { "foo:/bar", "foo", "/bar", nullptr, nullptr, nullptr, -1, "/bar", nullptr, nullptr, true, false },
        { "mailto:mduerst@ifi.unizh.ch", "mailto", "mduerst@ifi.unizh.ch", nullptr, nullptr, nullptr, -1, nullptr, nullptr, nullptr, true, true },
        { "MAILTO:mduerst@ifi.unizh.ch", "MAILTO", "mduerst@ifi.unizh.ch", nullptr, nullptr, nullptr, -1, nullptr, nullptr, nullptr, true, true },
        { "news:comp.infosystems.www.servers.unix", "news", "comp.infosystems.www.servers.unix", nullptr, nullptr, nullptr, -1, nullptr, nullptr, nullptr, true, true },
        { "urn:isbn:096139210x", "urn", "isbn:096139210x", nullptr, nullptr, nullptr, -1, nullptr, nullptr, nullptr, true, true },
        { "tel:+1-555", "tel", "+1-555", nullptr, nullptr, nullptr, -1, nullptr, nullptr, nullptr, true, true },
        { "file:///foo/bar", "file", "///foo/bar", nullptr, nullptr, nullptr, -1, "/foo/bar", nullptr, nullptr, true, false },
        { "file:///c:/temp/calculate.pl?", "file", "///c:/temp/calculate.pl?", nullptr, nullptr, nullptr, -1, "/c:/temp/calculate.pl", "", nullptr, true, false },
        { "s3://bucket/key", "s3", "//bucket/key", "bucket", nullptr, "bucket", -1, "/key", nullptr, nullptr, true, false },
        { "http://host/a/./b/../c", "http", "//host/a/./b/../c", "host", nullptr, "host", -1, "/a/./b/../c", nullptr, nullptr, true, false },
        { "http://host/../a", "http", "//host/../a", "host", nullptr, "host", -1, "/../a", nullptr, nullptr, true, false },
        { "http://www.google.com/search?q=cat#top", "http", "//www.google.com/search?q=cat", "www.google.com", nullptr, "www.google.com", -1, "/search", "q=cat", "top", true, false },
    };
    static const Integer CASE_NUMBER =
            sizeof(CASES) / sizeof(CASES[0]);

    for (Integer i = 0; i < CASE_NUMBER; i++) {
        AutoPtr<IURI> uri = NewUriOrDie(CASES[i].mSpec);
        if (uri == nullptr) {
            continue;
        }

        String text;
        Integer port = 0;
        Boolean flag = false;

        EXPECT_EQ(NOERROR, uri->GetScheme(text));
        ExpectWhatAJDKAnswered(CASES[i].mScheme, text, "scheme", CASES[i].mSpec);
        EXPECT_EQ(NOERROR, uri->GetSchemeSpecificPart(text));
        ExpectWhatAJDKAnswered(CASES[i].mSchemeSpecificPart, text,
                "scheme specific part", CASES[i].mSpec);
        EXPECT_EQ(NOERROR, uri->GetAuthority(text));
        ExpectWhatAJDKAnswered(CASES[i].mAuthority, text, "authority",
                CASES[i].mSpec);
        EXPECT_EQ(NOERROR, uri->GetUserInfo(text));
        ExpectWhatAJDKAnswered(CASES[i].mUserInfo, text, "user info",
                CASES[i].mSpec);
        EXPECT_EQ(NOERROR, uri->GetHost(text));
        ExpectWhatAJDKAnswered(CASES[i].mHost, text, "host", CASES[i].mSpec);
        EXPECT_EQ(NOERROR, uri->GetPort(port));
        EXPECT_EQ(CASES[i].mPort, port) << "port of " << CASES[i].mSpec;
        EXPECT_EQ(NOERROR, uri->GetPath(text));
        ExpectWhatAJDKAnswered(CASES[i].mPath, text, "path", CASES[i].mSpec);
        EXPECT_EQ(NOERROR, uri->GetQuery(text));
        ExpectWhatAJDKAnswered(CASES[i].mQuery, text, "query", CASES[i].mSpec);
        EXPECT_EQ(NOERROR, uri->GetFragment(text));
        ExpectWhatAJDKAnswered(CASES[i].mFragment, text, "fragment",
                CASES[i].mSpec);

        EXPECT_EQ(NOERROR, uri->IsAbsolute(flag));
        EXPECT_EQ(CASES[i].mAbsolute, flag) << "absolute of " << CASES[i].mSpec;
        EXPECT_EQ(NOERROR, uri->IsOpaque(flag));
        EXPECT_EQ(CASES[i].mOpaque, flag) << "opaque of " << CASES[i].mSpec;

        // What it was built from is what it writes out again
        EXPECT_STREQ(CASES[i].mSpec, Text(TextOf(uri))) << "toString of "
                << CASES[i].mSpec;
    }
}

/**
 * The specs a JDK refuses: some of them are the ones the constructor of
 * java.net.URI rejects, and three of them are ones that look legal and are
 * not - an authority with nothing in it needs something after it, and a
 * scheme has to be followed by a part that says something.
 */
TEST(URITest, TheSpecsAJDKRefuses)
{
    static const char* SPECS[] = {
        "//",
        "foo:",
        "foo:#f",
        "http://host name/path",
        "http://host^name#fragment",
        "http://us[]er@host/path?query#frag",
        "http://[ipv6address/apath#frag",
        "http://ipv6addr]ess/apath#frag",
        "http://user@[3ffe:2x00:100:7031::1]:80/test",
        "http://host/a#b#c",
        "a scheme://reg/",
        "1scheme://reg/",
        "%3",
        "http://host/%",
        "http://host/%zz",
        ":abc@mymail.com",
        "path[one",
        " ",
    };
    static const Integer SPEC_NUMBER =
            sizeof(SPECS) / sizeof(SPECS[0]);

    for (Integer i = 0; i < SPEC_NUMBER; i++) {
        EXPECT_TRUE(NewURI(SPECS[i]) == nullptr) << "spec: " << SPECS[i];
    }
}

/**
 * The normal form of every path: every "." is taken out, and every ".." is
 * taken out together with the segment before it - but a ".." that has nothing
 * in front of it to cancel stays, and a percent escaped dot is not a dot at
 * all and is left alone.
 */
TEST(URITest, TheNormalFormOfEveryPath)
{
    struct Case {
        const char* mSpec;
        const char* mNormal;
    };
    static const Case CASES[] = {
        { "http://host/../a/./b//c/.", "http://host/../a/b/c/" },
        { "http://a/b/c/./../../g", "http://a/g" },
        { "http://a/b/c/../../g", "http://a/g" },
        { "http://a/b/c/../../../g", "http://a/../g" },
        { "http://host/a/b/../../../x", "http://host/../x" },
        { "http://host/../../a", "http://host/../../a" },
        { "http://host/", "http://host/" },
        { "http://host/a/./b/../b/./c", "http://host/a/b/c" },
        { "//host/a/../b", "//host/b" },
        { "./a/./b", "a/b" },
        { "a/./b/../c", "a/c" },
        { "a/b/../../../c", "../c" },
        { "/../a", "/../a" },
        { "/a/..", "/" },
        { "/a/.", "/a/" },
        { ".", "" },
        { "..", ".." },
        { "/", "/" },
        { "http://host/%2E%2E/b", "http://host/%2E%2E/b" },
        { "http://host/a%2F../b", "http://host/a%2F../b" },
        { "foo:bar", "foo:bar" },
        { "foo:./bar", "foo:./bar" },
        { "http://host", "http://host" },
        { "", "" },
        { "?q", "?q" },
        { "#f", "#f" },
        { "http://host/a/..", "http://host/" },
        { "http://host/a/b/..", "http://host/a/" },
        { "http://host/./a", "http://host/a" },
    };
    static const Integer CASE_NUMBER =
            sizeof(CASES) / sizeof(CASES[0]);

    for (Integer i = 0; i < CASE_NUMBER; i++) {
        AutoPtr<IURI> uri = NewUriOrDie(CASES[i].mSpec);
        if (uri == nullptr) {
            continue;
        }

        AutoPtr<IURI> normalized;
        EXPECT_EQ(NOERROR, uri->Normalize(normalized));
        ASSERT_TRUE(normalized != nullptr) << "spec: " << CASES[i].mSpec;
        EXPECT_STREQ(CASES[i].mNormal, Text(TextOf(normalized)))
                << "spec: " << CASES[i].mSpec;
    }
}

/**
 * What every reference comes to when it is resolved against every kind of
 * base: one that names a scheme and a path, one that carries a fragment, one
 * that has no path at all, a relative one, and an opaque one (against which
 * nothing is ever resolved - the reference comes back as it is).
 */
TEST(URITest, ResolveAgainstEveryKindOfBase)
{
    struct Case {
        const char* mBase;
        const char* mReference;
        const char* mResolved;
    };
    static const Case CASES[] = {
        { "http://a/b/c/d;p?q", "g", "http://a/b/c/g" },
        { "http://a/b/c/d;p?q", "./g", "http://a/b/c/g" },
        { "http://a/b/c/d;p?q", "g/", "http://a/b/c/g/" },
        { "http://a/b/c/d;p?q", "/g", "http://a/g" },
        { "http://a/b/c/d;p?q", "//g", "http://g" },
        { "http://a/b/c/d;p?q", "?y", "http://a/b/c/d;p?y" },
        { "http://a/b/c/d;p?q", "g?y", "http://a/b/c/g?y" },
        { "http://a/b/c/d;p?q", "#s", "http://a/b/c/d;p?q#s" },
        { "http://a/b/c/d;p?q", "g#s", "http://a/b/c/g#s" },
        { "http://a/b/c/d;p?q", "g?y#s", "http://a/b/c/g?y#s" },
        { "http://a/b/c/d;p?q", ";x", "http://a/b/c/;x" },
        { "http://a/b/c/d;p?q", "g;x", "http://a/b/c/g;x" },
        { "http://a/b/c/d;p?q", "g;x?y#s", "http://a/b/c/g;x?y#s" },
        { "http://a/b/c/d;p?q", "", "http://a/b/c/d;p?q" },
        { "http://a/b/c/d;p?q", ".", "http://a/b/c/" },
        { "http://a/b/c/d;p?q", "./", "http://a/b/c/" },
        { "http://a/b/c/d;p?q", "..", "http://a/b/" },
        { "http://a/b/c/d;p?q", "../", "http://a/b/" },
        { "http://a/b/c/d;p?q", "../g", "http://a/b/g" },
        { "http://a/b/c/d;p?q", "../..", "http://a/" },
        { "http://a/b/c/d;p?q", "../../", "http://a/" },
        { "http://a/b/c/d;p?q", "../../g", "http://a/g" },
        { "http://a/b/c/d;p?q", "../../../g", "http://a/g" },
        { "http://a/b/c/d;p?q", "../../../../g", "http://a/g" },
        { "http://a/b/c/d;p?q", "/./g", "http://a/g" },
        { "http://a/b/c/d;p?q", "/../g", "http://a/g" },
        { "http://a/b/c/d;p?q", "g.", "http://a/b/c/g." },
        { "http://a/b/c/d;p?q", ".g", "http://a/b/c/.g" },
        { "http://a/b/c/d;p?q", "g..", "http://a/b/c/g.." },
        { "http://a/b/c/d;p?q", "..g", "http://a/b/c/..g" },
        { "http://a/b/c/d;p?q", "./../g", "http://a/b/g" },
        { "http://a/b/c/d;p?q", "./g/.", "http://a/b/c/g/" },
        { "http://a/b/c/d;p?q", "g/./h", "http://a/b/c/g/h" },
        { "http://a/b/c/d;p?q", "g/../h", "http://a/b/c/h" },
        { "http://a/b/c/d;p?q", "g;x=1/./y", "http://a/b/c/g;x=1/y" },
        { "http://a/b/c/d;p?q", "g;x=1/../y", "http://a/b/c/y" },
        { "http://a/b/c/d;p?q", "http://other/x", "http://other/x" },
        { "http://a/b/c/d;p?q", "mailto:z", "mailto:z" },
        { "http://a/b/c/d;p?q", "?q#f", "http://a/b/c/d;p?q#f" },
        { "http://a/b/c/d;p?q", "//h/x", "http://h/x" },
        { "http://a/b/c/d;p?q", "/", "http://a/" },
        { "http://a/b/c/d;p?q", "g?y#", "http://a/b/c/g?y#" },
        { "http://a/b/c/d;p?q", "#", "http://a/b/c/d;p?q#" },
        { "http://a/b/c/d;p?q", "?", "http://a/b/c/d;p?" },
        { "http://a/b/c/d;p?q#f", "g", "http://a/b/c/g" },
        { "http://a/b/c/d;p?q#f", "", "http://a/b/c/d;p?q" },
        { "http://a/b/c/d;p?q#f", "#s", "http://a/b/c/d;p?q#s" },
        { "http://a/b/c/d;p?q#f", "?y", "http://a/b/c/d;p?y" },
        { "http://a/b/c/d;p?q#f", "../g", "http://a/b/g" },
        { "http://a", "g", "http://ag" },
        { "http://a", "/g", "http://a/g" },
        { "http://a", "//g", "http://g" },
        { "http://a", "?y", "http://a?y" },
        { "http://a", "#s", "http://a#s" },
        { "http://a", "../g", "http://ag" },
        { "http://a/", "g", "http://a/g" },
        { "http://a/", "../g", "http://a/g" },
        { "http://a/", "./g", "http://a/g" },
        { "//host/a/b", "g", "//host/a/g" },
        { "//host/a/b", "/g", "//host/g" },
        { "//host/a/b", "//other/x", "//other/x" },
        { "//host/a/b", "?y", "//host/a/b?y" },
        { "a/b/c", "d", "a/b/d" },
        { "a/b/c", "/d", "/d" },
        { "a/b/c", "?q", "a/b/c?q" },
        { "a/b/c", "#f", "a/b/c#f" },
        { "a/b/c", "../d", "a/d" },
        { "a/b/c", "http://x/y", "http://x/y" },
        { "a/b/c", "//h/z", "//h/z" },
        { "mailto:a@b", "g", "g" },
        { "mailto:a@b", "/g", "/g" },
        { "mailto:a@b", "http://x/y", "http://x/y" },
        { "foo", "g", "g" },
        { "foo", "/g", "/g" },
        { "foo", "", "foo" },
    };
    static const Integer CASE_NUMBER =
            sizeof(CASES) / sizeof(CASES[0]);

    for (Integer i = 0; i < CASE_NUMBER; i++) {
        AutoPtr<IURI> base = NewUriOrDie(CASES[i].mBase);
        AutoPtr<IURI> child = NewUriOrDie(CASES[i].mReference);
        if (base == nullptr || child == nullptr) {
            continue;
        }

        AutoPtr<IURI> resolved;
        EXPECT_EQ(NOERROR, base->Resolve(child, resolved));
        ASSERT_TRUE(resolved != nullptr) << "base: " << CASES[i].mBase
                << ", reference: " << CASES[i].mReference;
        EXPECT_STREQ(CASES[i].mResolved, Text(TextOf(resolved)))
                << "base: " << CASES[i].mBase
                << ", reference: " << CASES[i].mReference;
    }
}

/**
 * What is left when one identifier is set against another: the part of the
 * second that is not already said by the first, or the second as it is when
 * the two have nothing in common - a different scheme, a different machine, or
 * a path that does not begin with the path of the first.
 */
TEST(URITest, RelativizeAgainstEveryKindOfBase)
{
    struct Case {
        const char* mBase;
        const char* mChild;
        const char* mRelative;
    };
    static const Case CASES[] = {
        { "http://host/a/b/c", "http://host/a/b/d", "d" },
        { "http://host/a/", "http://host/a/b", "b" },
        { "http://host/a/b", "http://host/a/b", "" },
        { "http://host/a/b/", "http://host/a/b/c", "c" },
        { "http://host/a/b", "http://host/a/bc", "bc" },
        { "http://host/x", "http://other/y", "http://other/y" },
        { "http://host/a/b/c", "http://host/a/b/d/e", "d/e" },
        { "http://host/a", "http://HOST/a", "http://HOST/a" },
        { "http://host/a", "http://host:80/a", "http://host:80/a" },
        { "http://host/a?q", "http://host/a", "" },
        { "http://host/a#f", "http://host/a", "" },
        { "mailto:a@b", "mailto:c@d", "mailto:c@d" },
        { "mailto:a@b", "http://host/a", "http://host/a" },
        { "http://host/a/b", "https://host/a/b", "https://host/a/b" },
        { "http://host", "http://host/a", "/a" },
        { "http://host/", "http://host", "http://host" },
        { "/a/b", "/a/c", "c" },
        { "a/b", "a/c", "c" },
        { "http://host/a/", "http://host/a/", "" },
        { "http://host/a/b/c?q#f", "http://host/a/b/d?q#f", "d?q#f" },
    };
    static const Integer CASE_NUMBER =
            sizeof(CASES) / sizeof(CASES[0]);

    for (Integer i = 0; i < CASE_NUMBER; i++) {
        AutoPtr<IURI> base = NewUriOrDie(CASES[i].mBase);
        AutoPtr<IURI> child = NewUriOrDie(CASES[i].mChild);
        if (base == nullptr || child == nullptr) {
            continue;
        }

        AutoPtr<IURI> relative;
        EXPECT_EQ(NOERROR, base->Relativize(child, relative));
        ASSERT_TRUE(relative != nullptr) << "base: " << CASES[i].mBase
                << ", child: " << CASES[i].mChild;
        EXPECT_STREQ(CASES[i].mRelative, Text(TextOf(relative)))
                << "base: " << CASES[i].mBase << ", child: " << CASES[i].mChild;
    }
}

/**
 * The order of every pair: the scheme first (without regard to case), then
 * whether the identifier names its thing without a path - such a one is
 * greater than one that has a path - then the machine, then the path, the
 * question and the fragment.
 */
TEST(URITest, TheOrderOfEveryPair)
{
    static const char* SPECS[] = {
        "http://host/a",
        "http://host/b",
        "http://host/a#x",
        "http://host/a?q",
        "http://host:80/a",
        "http://HOst/a",
        "mailto:a@b",
        "news:x",
        "urn:isbn:1",
        "foo:/bar",
        "/a",
        "a",
        "",
    };
    // The sign of what java.net.URI.compareTo answers for each pair
    static const Integer EXPECTED[13][13] = {
        0, -1, -1, -1, -1, 0, -1, -1, -1, 1, 1, 1, 1,
        1, 0, 1, 1, -1, 1, -1, -1, -1, 1, 1, 1, 1,
        1, -1, 0, -1, -1, 1, -1, -1, -1, 1, 1, 1, 1,
        1, -1, 1, 0, -1, 1, -1, -1, -1, 1, 1, 1, 1,
        1, 1, 1, 1, 0, 1, -1, -1, -1, 1, 1, 1, 1,
        0, -1, -1, -1, -1, 0, -1, -1, -1, 1, 1, 1, 1,
        1, 1, 1, 1, 1, 1, 0, -1, -1, 1, 1, 1, 1,
        1, 1, 1, 1, 1, 1, 1, 0, -1, 1, 1, 1, 1,
        1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1,
        -1, -1, -1, -1, -1, -1, -1, -1, -1, 0, 1, 1, 1,
        -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0, -1, 1,
        -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 1, 0, 1,
        -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0,
    };
    static const Integer SPEC_NUMBER =
            sizeof(SPECS) / sizeof(SPECS[0]);

    for (Integer i = 0; i < SPEC_NUMBER; i++) {
        for (Integer j = 0; j < SPEC_NUMBER; j++) {
            AutoPtr<IURI> a = NewUriOrDie(SPECS[i]);
            AutoPtr<IURI> b = NewUriOrDie(SPECS[j]);
            if (a == nullptr || b == nullptr) {
                continue;
            }

            Integer result = 0;
            EXPECT_EQ(NOERROR, a->CompareTo(b, result));
            Integer expected = EXPECTED[i][j];
            Integer got = result < 0 ? -1 : (result > 0 ? 1 : 0);
            EXPECT_EQ(expected, got) << SPECS[i] << " against " << SPECS[j];
        }
    }
}

/**
 * Which two identifiers are the same one. java.net.URI compares the parts as
 * they were spelled, not as they come out decoded: the kind of identifier and
 * the machine are compared without regard to case, the path, the question and
 * the fragment are compared as they stand, and a port that is not there is not
 * the same as any port that is.
 */
TEST(URITest, TwoIdentifiersWrittenTheSameWayAreTheSameIdentifier)
{
    struct Case {
        const char* mOne;
        const char* mAnother;
        Boolean mSame;
    };
    static const Case CASES[] = {
        { "http://host/a", "http://host/a", true },
        { "http://host/a", "HTTP://HOST/A", false },
        { "http://host/a", "http://host/A", false },
        { "http://host/a", "http://host:80/a", false },
        { "http://host/a", "http://host/a/", false },
        { "http://host/a?q", "http://host/a", false },
        { "http://host/a#f", "http://host/a", false },
        { "http://host/a", "http://host/a?q", false },
        { "http://host/%41", "http://host/aA", false },
        { "http://host/a%2Fb", "http://host/a/b", false },
        { "mailto:a@b", "mailto:a@b", true },
        { "mailto:a@b", "MAILTO:a@b", true },
        { "mailto:a@b", "mailto:c@d", false },
        { "foo:bar", "foo:/bar", false },
        { "foo:bar", "foo:bar", true },
        { "http://host/a", "https://host/a", false },
        { "http://host/a", "http://other/a", false },
        { "/a", "/a", true },
        { "a", "A", false },
        { "", "", true },
        { "http://host/a#f", "http://host/a#f", true },
        { "http://host/a#f", "http://host/a#g", false },
        { "http://host/a%2fb", "http://host/a%2Fb", true },
        { "http://host/a%2Fb", "http://host/a/b", false },
        { "http://host/a%41", "http://host/A", false },
        { "http://HOST/a", "http://host/a", true },
        { "http://user@host/a", "http://host/a", false },
        { "http://host:80/a", "http://host:80/a", true },
        { "http://host/a", "http://host/a#", false },
        { "foo:%41", "foo:A", false },
        { "foo:%41", "foo:%41", true },
        { "http://host/a?q", "http://host/a?Q", false },
    };
    static const Integer CASE_NUMBER =
            sizeof(CASES) / sizeof(CASES[0]);

    for (Integer i = 0; i < CASE_NUMBER; i++) {
        AutoPtr<IURI> one = NewUriOrDie(CASES[i].mOne);
        AutoPtr<IURI> another = NewUriOrDie(CASES[i].mAnother);
        if (one == nullptr || another == nullptr) {
            continue;
        }

        AutoPtr<IObject> object = IObject::Probe(one.Get());
        ASSERT_TRUE(object != nullptr);

        Boolean same = false;
        EXPECT_EQ(NOERROR, object->Equals(IObject::Probe(another.Get()), same));
        EXPECT_EQ(CASES[i].mSame, same) << CASES[i].mOne << " against "
                << CASES[i].mAnother;

        // Whatever it answers, it has to answer the same thing both ways
        // round, and an identifier is always the same as itself
        Boolean backAgain = false;
        AutoPtr<IObject> otherObject = IObject::Probe(another.Get());
        EXPECT_EQ(NOERROR, otherObject->Equals(IObject::Probe(one.Get()),
                backAgain));
        EXPECT_EQ(same, backAgain) << CASES[i].mOne << " against "
                << CASES[i].mAnother;

        Boolean itself = false;
        EXPECT_EQ(NOERROR, object->Equals(IObject::Probe(one.Get()), itself));
        EXPECT_TRUE(itself) << CASES[i].mOne;
    }
}

/**
 * The hash of an identifier: the number java.net.URI answers, which is put
 * together out of every part of it. Two that are the same identifier have to
 * be given the same number.
 */
TEST(URITest, TheHashItAnswersIsTheOneJavaAnswers)
{
    struct Case {
        const char* mSpec;
        Integer mHash;
    };
    static const Case CASES[] = {
        { "", 0 },
        { "a", 97 },
        { "/a", 1554 },
        { "http://host", -49697405 },
        { "http://host/", -6291918 },
        { "http://host/a", 1385454229 },
        { "HTTP://HOST/A", 1355901557 },
        { "http://host/a?q", -440654222 },
        { "http://host/a#f", -1907102401 },
        { "http://user@host:80/a?q#f", 823249094 },
        { "mailto:a@b", 79309521 },
        { "foo:bar", 12997197 },
        { "urn:isbn:096139210x", -542917180 },
        { "http://[::1]:80/a", -14016979 },
        { "http://host/a%2fb", -640758946 },
        { "http://host/a%2Fb", -640758946 },
        { "http://host/a%41", -1834934381 },
        { "http://HOST/a", 1385454229 },
        { "http://user@host/a", -814099252 },
        { "http://host:80/a", 1385612098 },
        { "http://host/a?q", -440654222 },
    };
    static const Integer CASE_NUMBER =
            sizeof(CASES) / sizeof(CASES[0]);

    for (Integer i = 0; i < CASE_NUMBER; i++) {
        AutoPtr<IURI> uri = NewUriOrDie(CASES[i].mSpec);
        if (uri == nullptr) {
            continue;
        }

        AutoPtr<IObject> object = IObject::Probe(uri.Get());
        ASSERT_TRUE(object != nullptr);

        Long hash = 0;
        EXPECT_EQ(NOERROR, object->GetHashCode(hash));
        EXPECT_EQ(static_cast<Long>(CASES[i].mHash), hash)
                << "spec: " << CASES[i].mSpec;
    }
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

/** A part of a URI written the way the table writes it: ~ is nothing at all,
 * <> is there but empty. */
static String PartOf(
    /* [in] */ const String& part)
{
    if (part.IsNull()) {
        return String("~");
    }
    if (part.IsEmpty()) {
        return String("<>");
    }
    return part;
}

/** What a URI is made of, all in one line, the way the table writes it. */
static String PartsOf(
    /* [in] */ IURI* uri)
{
    Boolean absolute = false;
    String scheme;
    String authority;
    String host;
    String path;
    String query;
    String fragment;
    Integer port = -2;

    uri->IsAbsolute(absolute);
    uri->GetScheme(scheme);
    uri->GetAuthority(authority);
    uri->GetHost(host);
    uri->GetPort(port);
    uri->GetPath(path);
    uri->GetQuery(query);
    uri->GetFragment(fragment);

    AutoPtr<IURI> normalized;
    String norm;
    if (SUCCEEDED(uri->Normalize(normalized)) && nullptr != normalized) {
        normalized->ToString(norm);
    }

    return (absolute ? String("T") : String("F")) + "|" + PartOf(scheme) + "|"
            + PartOf(authority) + "|" + PartOf(host) + "|" + String::Format("%d", port)
            + "|" + PartOf(path) + "|" + PartOf(query) + "|" + PartOf(fragment)
            + "|" + PartOf(norm);
}

/**
 * What java makes of a URI written in the many ways one can be written, taken
 * from a JDK run: what is a scheme and what is not, what stands for an
 * authority when one is written without a scheme, how the path is read when
 * the URI is opaque, what the escapes come back as, and what normalizing does
 * to a path that walks up and down again.
 */
TEST(URITest, WhatJavaMakesOfTheseURIs)
{
    struct {
        const char* spec;
        const char* parts;
    }
    CASES[] = {
        { "http://example.com/a/b?q=1#f", "T|http|example.com|example.com|-1|/a/b|q=1|f|http://example.com/a/b?q=1#f" },
        { "http://example.com:8080/a", "T|http|example.com:8080|example.com|8080|/a|~|~|http://example.com:8080/a" },
        { "http://user:pw@example.com/a", "T|http|user:pw@example.com|example.com|-1|/a|~|~|http://user:pw@example.com/a" },
        { "http://example.com/a/./b/../c", "T|http|example.com|example.com|-1|/a/./b/../c|~|~|http://example.com/a/c" },
        { "HTTP://Example.COM/A", "T|HTTP|Example.COM|Example.COM|-1|/A|~|~|HTTP://Example.COM/A" },
        { "mailto:a@b.c", "T|mailto|~|~|-1|~|~|~|mailto:a@b.c" },
        { "file:/a/b", "T|file|~|~|-1|/a/b|~|~|file:/a/b" },
        { "file:///a/b", "T|file|~|~|-1|/a/b|~|~|file:///a/b" },
        { "a/b", "F|~|~|~|-1|a/b|~|~|a/b" },
        { "a:b", "T|a|~|~|-1|~|~|~|a:b" },
        { "/a/b", "F|~|~|~|-1|/a/b|~|~|/a/b" },
        { "?q", "F|~|~|~|-1|<>|q|~|?q" },
        { "#f", "F|~|~|~|-1|<>|~|f|#f" },
        { "", "F|~|~|~|-1|<>|~|~|<>" },
        { "http://example.com", "T|http|example.com|example.com|-1|<>|~|~|http://example.com" },
        { "http://example.com/", "T|http|example.com|example.com|-1|/|~|~|http://example.com/" },
        { "//example.com/a", "F|~|example.com|example.com|-1|/a|~|~|//example.com/a" },
        { "http://example.com/%41", "T|http|example.com|example.com|-1|/A|~|~|http://example.com/%41" },
        { "http://example.com/a%2fb", "T|http|example.com|example.com|-1|/a/b|~|~|http://example.com/a%2fb" },
        { "http://[::1]:8080/a", "T|http|[::1]:8080|[::1]|8080|/a|~|~|http://[::1]:8080/a" }
    };

    for (Integer i = 0; i < (Integer)(sizeof(CASES) / sizeof(CASES[0])); i++) {
        AutoPtr<IURI> uri;
        ECode ec = CURI::New(String(CASES[i].spec), IID_IURI, (IInterface**)&uri);
        ASSERT_EQ(NOERROR, ec) << CASES[i].spec;
        ASSERT_TRUE(uri != nullptr) << CASES[i].spec;
        EXPECT_STREQ(CASES[i].parts, PartsOf(uri).string()) << CASES[i].spec;
    }

    // And what is not a URI at all is refused.
    const char* invalid[] = {
        "http://example.com/a b", "http:", "http://", "http://exa mple.com/"
    };
    for (Integer i = 0; i < 4; i++) {
        AutoPtr<IURI> uri;
        ECode ec = CURI::New(String(invalid[i]), IID_IURI, (IInterface**)&uri);
        EXPECT_NE(NOERROR, ec) << invalid[i];
        EXPECT_TRUE(uri == nullptr) << invalid[i];
    }
}

