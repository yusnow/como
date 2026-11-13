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

#include "como/core/CoreUtils.h"
#include "como/core/HardcodedSystemProperties.h"
#include "como/core/System.h"
#include "como/io/CBufferedOutputStream.h"
#include "como/io/CFileOutputStream.h"
#include "como/io/CPrintStream.h"
#include "como/io/CPrintWriter.h"
#include "como/io/CStringWriter.h"
#include "como/io/FileDescriptor.h"
#include "como/util/CLocale.h"
#include "como/util/CProperties.h"
#include "como.io.IPrintWriter.h"
#include "como.io.IStringWriter.h"
#include "como.util.IHashtable.h"
#include "libcore/io/Libcore.h"
#include <comolog.h>
#include <time.h>
#include <sys/time.h>

using como::io::CBufferedOutputStream;
using como::io::CFileOutputStream;
using como::io::CPrintStream;
using como::io::CPrintWriter;
using como::io::CStringWriter;
using como::io::FileDescriptor;
using como::io::IFileDescriptor;
using como::io::IID_IOutputStream;
using como::io::IID_IPrintStream;
using como::io::IID_IPrintWriter;
using como::io::IID_IStringWriter;
using como::io::IOutputStream;
using como::io::IPrintWriter;
using como::io::IStringWriter;
using como::util::CLocale;
using como::util::CProperties;
using como::util::IHashtable;
using como::util::IID_IHashtable;
using como::util::IID_IProperties;
using libcore::io::Libcore;

namespace como {
namespace core {

INIT_PROI_1 AutoPtr<IProperties> System::sProps;
INIT_PROI_1 AutoPtr<IProperties> System::sUnchangeableProps;
INIT_PROI_1 String System::sLineSeparator;

// Guards the one-shot bootstrap of the property table: a lookup performed
// while the table is being built must not re-enter the build.
static Boolean sInitializing = false;

static CONS_PROI_4 void StaticInitializeSystem()
{
    if (FAILED(System::StaticInitialize())) {
        Logger::E("System", "Failed to initialize the system properties.");
    }
}

AutoPtr<IPrintStream> System::NewPrintStream(
    /* [in] */ Boolean isErr,
    /* [in] */ const String& encodingKey)
{
    AutoPtr<IFileDescriptor> fd = isErr ? FileDescriptor::GetERR() : FileDescriptor::GetOUT();
    if (nullptr == fd) {
        return nullptr;
    }

    AutoPtr<IOutputStream> fos;
    if (FAILED(CFileOutputStream::New(fd, IID_IOutputStream, (IInterface**)&fos))) {
        return nullptr;
    }

    AutoPtr<IOutputStream> bos;
    if (FAILED(CBufferedOutputStream::New(fos, 128, IID_IOutputStream, (IInterface**)&bos))) {
        return nullptr;
    }

    String encoding;
    GetProperty(encodingKey, encoding);

    AutoPtr<IPrintStream> ps;
    ECode ec;
    if (encoding.IsNull() || encoding.IsEmpty()) {
        ec = CPrintStream::New(bos, true, IID_IPrintStream, (IInterface**)&ps);
    } else {
        ec = CPrintStream::New(bos, true, encoding, IID_IPrintStream, (IInterface**)&ps);
    }
    if (FAILED(ec)) {
        return nullptr;
    }
    return ps;
}

AutoPtr<IPrintStream> System::GetOut()
{
    static AutoPtr<IPrintStream> sOut = NewPrintStream(false, String("stdout.encoding"));
    return sOut;
}

AutoPtr<IPrintStream> System::GetErr()
{
    static AutoPtr<IPrintStream> sErr = NewPrintStream(true, String("stderr.encoding"));
    return sErr;
}

AutoPtr<ISecurityManager> System::GetSecurityManager()
{
    return nullptr;
}

Long System::GetCurrentTimeMillis()
{
    struct timeval tv;
    gettimeofday(&tv, (struct timezone*)nullptr);
    Long when = tv.tv_sec * 1000LL + tv.tv_usec / 1000;
    return when;
}

Long System::GetNanoTime()
{
    timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return static_cast<Long>(now.tv_sec) * 1000000000LL + now.tv_nsec;
    // 987654321
}

AutoPtr<IProperties> System::InitUnchangeableSystemProperties()
{
    AutoPtr<IHashtable> p;
    if (FAILED(CProperties::New(IID_IHashtable, (IInterface**)&p)))
        return nullptr;

    p->Put(CoreUtils::Box(String("como.class.path")), CoreUtils::Box(String(getenv("CLASS_PATH"))));

    Integer N = ArrayLength(HardcodedSystemProperties::STATIC_PROPERTIES);
    for (Integer i = 0; i < N; i++) {
        String pair[2] = {HardcodedSystemProperties::STATIC_PROPERTIES[i][0],
                          HardcodedSystemProperties::STATIC_PROPERTIES[i][1]};
        Boolean contains;
        if (p->ContainsKey(CoreUtils::Box(pair[0]), contains), contains) {
            LogE(String("Ignoring command line argument: -D") + pair[0]);
        }
        if (pair[1].IsNull()) {
            p->Remove(CoreUtils::Box(pair[0]));
        } else {
            p->Put(CoreUtils::Box(pair[0]), CoreUtils::Box(pair[1]));
        }
    }

    return IProperties::Probe(p);
}

AutoPtr<IProperties> System::InitProperties()
{
    AutoPtr<PropertiesWithNonOverrideableDefaults> p = new PropertiesWithNonOverrideableDefaults();
    if (nullptr == p)
        return nullptr;

    if (FAILED(p->Constructor(sUnchangeableProps)))
        return nullptr;

    if (nullptr == SetDefaultChangeableProperties(p))
        return nullptr;

    return p.Get();
}

AutoPtr<IProperties> System::SetDefaultChangeableProperties(
    /* [in] */ IProperties* p)
{
    ECode ec;
    Boolean contains;

    /**
     * What is asked about is the table of properties that cannot be changed,
     * and that table is not there when the component that makes it could not
     * be loaded - a library that is missing, or one whose metadata does not
     * read. There is then nothing to decide against, and asking the table
     * anyway is asking nothing at all.
     */
    AutoPtr<IHashtable> unchangeable = IHashtable::Probe(sUnchangeableProps);
    if (nullptr == unchangeable) {
        return nullptr;
    }

    String tmpdirProp("como.io.tmpdir");
    if (unchangeable->ContainsKey(CoreUtils::Box(tmpdirProp), contains), !contains) {
        ec = p->SetProperty(tmpdirProp, String("/tmp"));
        if (FAILED(ec))
            return nullptr;
    }

    String uhProp("user.home");
    if (unchangeable->ContainsKey(CoreUtils::Box(uhProp), contains), !contains) {
        ec = p->SetProperty(uhProp, String(""));
        if (FAILED(ec))
            return nullptr;
    }

    return p;
}

ECode System::SetUnchangeableSystemProperty(
    /* [in] */ const String& key,
    /* [in] */ const String& value)
{
    FAIL_RETURN(CheckKey(key));
    if (nullptr == sUnchangeableProps) {
        FAIL_RETURN(StaticInitialize());
    }
    AutoPtr<IHashtable> unchangeable = IHashtable::Probe(sUnchangeableProps);
    if (nullptr == unchangeable) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    unchangeable->Put(CoreUtils::Box(key), CoreUtils::Box(value));
    return NOERROR;
}

ECode System::AddLegacyLocaleSystemProperties()
{
    String locale;
    FAIL_RETURN(GetProperty("user.locale", "", locale));
    if (!locale.IsEmpty()) {
        AutoPtr<ILocale> l = CLocale::ForLanguageTag(locale);
        if (nullptr == l) {
            return NOERROR;
        }
        String language, country, variant;
        l->GetLanguage(language);
        l->GetCountry(country);
        l->GetVariant(variant);
        SetUnchangeableSystemProperty("user.language", language);
        SetUnchangeableSystemProperty("user.region", country);
        SetUnchangeableSystemProperty("user.variant", variant);
    } else {
        // If "user.locale" isn't set we fall back to our old defaults of
        // language="en" and region="US" (if unset) and don't attempt to set it.
        // The Locale class will fall back to using user.language and
        // user.region if unset.
        String language, region;
        FAIL_RETURN(GetProperty("user.language", "", language));
        FAIL_RETURN(GetProperty("user.region", "", region));

        if (language.IsEmpty()) {
            SetUnchangeableSystemProperty("user.language", "en");
        }

        if (region.IsEmpty()) {
            SetUnchangeableSystemProperty("user.region", "US");
        }
    }
    return NOERROR;
}

AutoPtr<IProperties> System::GetProperties()
{
    if (nullptr == sProps) {
        StaticInitialize();
    }
    return sProps;
}

ECode System::GetProperty(
    /* [in] */ const String& key,
    /* [out] */ String& value)
{
    FAIL_RETURN(CheckKey(key));
    AutoPtr<ISecurityManager> sm = GetSecurityManager();
    if (nullptr != sm) {
        FAIL_RETURN(sm->CheckPropertyAccess(key));
    }

    // The property table is built by the library constructor, but a host which
    // does not start the COMO runtime (NativeRuntime) never runs it, so make
    // sure it exists before it is read: a missing table is the reason every
    // caller used to keep its own fallback for a property that was really
    // there.
    if (nullptr == sProps) {
        FAIL_RETURN(StaticInitialize());
    }

    return sProps->GetProperty(key, value);
}

ECode System::GetProperty(
    /* [in] */ const String& key,
    /* [in] */ const String& def,
    /* [out] */ String& value)
{
    FAIL_RETURN(CheckKey(key));
    AutoPtr<ISecurityManager> sm = GetSecurityManager();
    if (nullptr != sm) {
        FAIL_RETURN(sm->CheckPropertyAccess(key));
    }

    if (nullptr == sProps) {
        FAIL_RETURN(StaticInitialize());
    }

    return sProps->GetProperty(key, def, value);
}

ECode System::CheckKey(
    /* [in] */ const String& key)
{
    // java asks about the key before it asks about the property: nothing is a
    // key that was not given (NullPointerException) and an empty text is a key
    // that names nothing (IllegalArgumentException). Neither is a failure of
    // this library, so neither is written out as one.
    if (key.IsNull()) {
        return E_NULL_POINTER_EXCEPTION;
    }
    if (key.IsEmpty()) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    return NOERROR;
}

ECode System::GetEnv(
    /* [in] */ const String& name,
    /* [out] */ String* value)
{
    VALIDATE_NOT_NULL(value);

    if (name.IsNull()) {
        // A name that was not given is not a variable that is not there: java
        // answers NullPointerException, and so does this, without writing it
        // out as a failure.
        return E_NULL_POINTER_EXCEPTION;
    }

    return Libcore::GetOs()->Getenv(name, value);
}

ECode System::Log(
    /* [in] */ Char type,
    /* [in] */ const String& message,
    /* [in] */ IStackTrace* st)
{
    Integer level;
    switch (type) {
        case U'D':
        case U'd':
            level = Logger::DEBUG;
            break;
        case U'E':
        case U'e':
            level = Logger::ERROR;
            break;
        case U'V':
        case U'v':
            level = Logger::VERBOSE;
            break;
        case U'W':
        case U'w':
            level = Logger::WARNING;
            break;
        default:
            level = Logger::VERBOSE;
            break;
    }

    Logger::Log(level, "System", "%s", message.string());
    if (nullptr != st) {
        AutoPtr<IStringWriter> sw;
        FAIL_RETURN(CStringWriter::New(IID_IStringWriter, (IInterface**)&sw));

        AutoPtr<IPrintWriter> pw;
        FAIL_RETURN(CPrintWriter::New(IWriter::Probe(sw), IID_IPrintWriter, (IInterface**)&pw));

        st->PrintStackTrace(pw);
        String backtrace;
        sw->ToString(backtrace);
        Logger::Log(level, "System", "\n%s", backtrace.string());
    }

    return NOERROR;
}

ECode System::StaticInitialize()
{
    if (nullptr != sProps || sInitializing) {
        return NOERROR;
    }

    sInitializing = true;

    sUnchangeableProps = InitUnchangeableSystemProperties();
    sProps = InitProperties();
    if (nullptr == sProps) {
        sInitializing = false;
        return E_OUT_OF_MEMORY_ERROR;
    }

    AddLegacyLocaleSystemProperties();

    sProps->GetProperty("line.separator", sLineSeparator);

    sInitializing = false;

    return NOERROR;
}

//----------------------------------------------------------------------

ECode System::PropertiesWithNonOverrideableDefaults::Constructor(
    /* [in] */ IProperties* defaults)
{
    return Properties::Constructor(defaults);
}

ECode System::PropertiesWithNonOverrideableDefaults::Clone(
    /* [in] */ const InterfaceID& iid,
    /* [out] */ IInterface** obj)
{
    VALIDATE_NOT_NULL(obj);

    AutoPtr<PropertiesWithNonOverrideableDefaults> copy =
            new PropertiesWithNonOverrideableDefaults();
    if (nullptr == copy) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    // The copy stands on the same settings this one stands on and holds what
    // this one holds, which is what java's clone of a table of settings is: a
    // shallow copy of the pairs, with the chain of defaults it was built with.
    FAIL_RETURN(copy->Constructor(mDefaults));
    FAIL_RETURN(CloneImpl(copy.Get()));

    // The interface asked for is the one handed back: a table of settings
    // answers through more than one of them, and the pointer of one is not the
    // pointer of the other.
    *obj = copy->Probe(iid);
    REFCOUNT_ADD(*obj);
    return NOERROR;
}

ECode System::PropertiesWithNonOverrideableDefaults::ToString(
    /* [in] */ String& str)
{
    // The text of a table of settings is the one the table writes, which is
    // java's as well: "{name=value, name=value}", and "{}" for one that holds
    // nothing.
    return Hashtable::ToString(str);
}

}  // namespace core
}  // namespace como
