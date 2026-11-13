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

#ifndef COMO_CORE_SYSTEM_H_
#define COMO_CORE_SYSTEM_H_

#include "como/util/Properties.h"
#include "como.core.ISecurityManager.h"
#include "como.core.IStackTrace.h"
#include "como.io.IPrintStream.h"
#include "como.util.IProperties.h"
#include <comosp.h>
#include <comotypes.h>

using como::io::IPrintStream;
using como::util::IProperties;
using como::util::Properties;

namespace como {
namespace core {

static CONS_PROI_4 void StaticInitializeSystem();

class COM_PUBLIC System {
protected:
    class PropertiesWithNonOverrideableDefaults
        : public Properties
    {
    public:
        ECode Constructor(
            /* [in] */ IProperties* defaults);

        ECode Clone(
            /* [in] */ const InterfaceID& iid,
            /* [out] */ IInterface** obj) override;

        ECode ToString(
            /* [in] */ String& str) override;
    };

public:
    /**
     * Answers the table of settings the system stands on - the one
     * System.getProperty reads - which is the live table and not a copy of
     * it, as java's System.getProperties answers as well.
     */
    static AutoPtr<IProperties> GetProperties();

    static AutoPtr<IPrintStream> GetOut();

    static AutoPtr<IPrintStream> GetErr();

    static AutoPtr<ISecurityManager> GetSecurityManager();

    static Long GetCurrentTimeMillis();

    static Long GetNanoTime();

    static ECode SetUnchangeableSystemProperty(
        /* [in] */ const String& key,
        /* [in] */ const String& value);

    static String GetLineSeparator();

    static ECode GetProperty(
        /* [in] */ const String& key,
        /* [out] */ String& value);

    static ECode GetProperty(
        /* [in] */ const String& key,
        /* [in] */ const String& def,
        /* [out] */ String& value);

    static ECode GetEnv(
        /* [in] */ const String& name,
        /* [out] */ String* value);

    static ECode LogE(
        /* [in] */ const String& message);

    static ECode LogW(
        /* [in] */ const String& message,
        /* [in] */ IStackTrace* st);

    static ECode StaticInitialize();

private:
    System();

    static AutoPtr<IProperties> InitUnchangeableSystemProperties();

    static AutoPtr<IProperties> InitProperties();

    static AutoPtr<IProperties> SetDefaultChangeableProperties(
        /* [in] */ IProperties* p);

    /**
     * Builds the PrintStream behind GetOut and GetErr: a buffered stream on
     * top of the standard file descriptor, flushing on every newline, with the
     * encoding the platform properties ask for when they name one.
     */
    static AutoPtr<IPrintStream> NewPrintStream(
        /* [in] */ Boolean isErr,
        /* [in] */ const String& encodingKey);

    static ECode AddLegacyLocaleSystemProperties();

    static ECode CheckKey(
        /* [in] */ const String& key);

    static ECode Log(
        /* [in] */ Char type,
        /* [in] */ const String& message,
        /* [in] */ IStackTrace* st);

private:
    static AutoPtr<IProperties> sProps;

    static AutoPtr<IProperties> sUnchangeableProps;

    static String sLineSeparator;

    friend void StaticInitializeSystem();
};

inline String System::GetLineSeparator() {
    return sLineSeparator;
}

inline ECode System::LogE(
    /* [in] */ const String& message) {
    return Log(U'E', message, nullptr);
}

inline ECode System::LogW(
    /* [in] */ const String& message,
    /* [in] */ IStackTrace* st) {
    return Log(U'W', message, st);
}

}  // namespace core
}  // namespace como

#endif  // COMO_CORE_SYSTEM_H_
