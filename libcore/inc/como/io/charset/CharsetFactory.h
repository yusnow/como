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

#ifndef COMO_IO_CHARSET_CHARSETFACTORY_H_
#define COMO_IO_CHARSET_CHARSETFACTORY_H_

#include "como.io.charset.ICharset.h"
#include "como.util.ISortedMap.h"

using como::util::ISortedMap;

namespace como {
namespace io {
namespace charset {

class COM_PUBLIC CharsetFactory {
public:
    static ECode ForName(
        /* [in] */ const String& charsetName,
        /* [out] */ AutoPtr<ICharset>& cs);

    static ECode ForNameUEE(
        /* [in] */ const String& charsetName,
        /* [out] */ AutoPtr<ICharset>& cs);

    /**
     * The three questions a caller asks the registry without naming a
     * charset: whether a name is one this process has, the whole table of
     * them, and the one a caller that names none gets. They are the
     * counterparts of Charset.isSupported, Charset.availableCharsets and
     * Charset.defaultCharset, which are static in java and so are here.
     */
    static ECode IsSupported(
        /* [in] */ const String& charsetName,
        /* [out] */ Boolean& supported);

    static ECode AvailableCharsets(
        /* [out] */ AutoPtr<ISortedMap>& map);

    static AutoPtr<ICharset> GetDefaultCharset();

private:
    CharsetFactory();
};

}  // namespace charset
}  // namespace io
}  // namespace como

#endif  // COMO_IO_CHARSET_CHARSETFACTORY_H_
