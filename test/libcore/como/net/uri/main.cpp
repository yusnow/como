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

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
