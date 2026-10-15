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

#ifndef COMO_NET_CURI_H_
#define COMO_NET_CURI_H_

#include "como.net.IURI.h"
#include "_como_net_CURI.h"
#include <comoobj.h>

namespace como {
namespace net {

/**
 * The COMO counterpart of java.net.URI.
 *
 * A URI is parsed once, in the constructor, into the scheme, the authority
 * (which is further split into the user info, the host and the port), the
 * path, the query and the fragment. The components are kept exactly as they
 * were spelled in the original string, percent escapes included, so that
 * ToString() always returns the very same string the object was built from.
 * That raw form is also what the derivation operations copy from one URI to
 * the next; the accessors of IURI report the components decoded. A URI that
 * comes out of Normalize(), Resolve() or Relativize() was not built from a
 * string and rebuilds it on demand instead.
 *
 * The grammar and the validation rules are those of RFC 2396 as it is
 * implemented by java.net.URI: the authority is accepted either in the
 * server based form (user info, host, port) or in the registry based form,
 * IPv6 literals are accepted between square brackets, and a character that
 * is not legal in a component is rejected unless it is percent escaped.
 *
 * Normalize(), Resolve() and Relativize() implement the RFC 2396 section 5
 * algorithms, including the RFC 3986 changes java.net.URI carries.
 */
Coclass(CURI), public Object, public IURI {
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    /**
     * The counterpart of URI(String str). The string must be a legal URI,
     * otherwise E_URI_SYNTAX_EXCEPTION is returned.
     */
    ECode Constructor(
        /* [in] */ const String& spec);

    ECode GetAuthority(
        /* [out] */ String& authority) override;

    ECode GetFragment(
        /* [out] */ String& fragment) override;

    ECode GetHost(
        /* [out] */ String& host) override;

    ECode GetPath(
        /* [out] */ String& path) override;

    ECode GetPort(
        /* [out] */ Integer& port) override;

    ECode GetQuery(
        /* [out] */ String& query) override;

    ECode GetScheme(
        /* [out] */ String& scheme) override;

    ECode GetSchemeSpecificPart(
        /* [out] */ String& schemeSpecificPart) override;

    ECode GetUserInfo(
        /* [out] */ String& userInfo) override;

    ECode IsAbsolute(
        /* [out] */ Boolean& absolute) override;

    ECode IsOpaque(
        /* [out] */ Boolean& opaque) override;

    ECode ToString(
        /* [out] */ String& desc) override;

    ECode CompareTo(
        /* [in] */ IURI* that,
        /* [out] */ Integer& result) override;

    ECode Normalize(
        /* [out] */ AutoPtr<IURI>& normalized) override;

    ECode Relativize(
        /* [in] */ IURI* that,
        /* [out] */ AutoPtr<IURI>& relative) override;

    ECode Resolve(
        /* [in] */ IURI* that,
        /* [out] */ AutoPtr<IURI>& resolved) override;

    /**
     * Whether two identifiers name the same thing. java.net.URI compares the
     * parts as they were spelled, not as they come out decoded: the kind of
     * identifier and the machine are compared without regard to case, the
     * path, the question and the fragment are compared as they stand, and a
     * port that is not there is not the same as any port that is.
     */
    ECode Equals(
        /* [in] */ IInterface* other,
        /* [out] */ Boolean& result) override;

    /**
     * The number java.net.URI answers for an identifier, put together out of
     * every part of it. Two that name the same thing are given the same
     * number.
     */
    ECode GetHashCode(
        /* [out] */ Long& hash) override;

private:
    /**
     * Builds a URI out of components that are already in their raw form.
     * The counterpart of the private components constructor of
     * java.net.URI, the one the derivation operations use.
     */
    static ECode MakeUri(
        /* [in] */ const String& scheme,
        /* [in] */ const String& authority,
        /* [in] */ const String& userInfo,
        /* [in] */ const String& host,
        /* [in] */ Integer port,
        /* [in] */ const String& path,
        /* [in] */ const String& query,
        /* [in] */ const String& fragment,
        /* [out] */ AutoPtr<IURI>& uri);

    /** The string this URI was built from, unset for a derived URI. */
    String mSpec;

    /** The raw scheme name, unset for a relative URI. */
    String mScheme;

    /** The raw scheme specific part. */
    String mSchemeSpecificPart;

    /** The raw authority, unset when it is not defined. */
    String mAuthority;

    /** The raw user info of a server based authority, unset when absent. */
    String mUserInfo;

    /** The host of a server based authority, unset when absent. */
    String mHost;

    /** The port of a server based authority, -1 when absent. */
    Integer mPort = -1;

    /** The raw path, unset when the scheme specific part is opaque. */
    String mPath;

    /** The raw query, unset when absent. */
    String mQuery;

    /** The raw fragment, unset when absent. */
    String mFragment;
};

}  // namespace net
}  // namespace como

#endif  // COMO_NET_CURI_H_
