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

#include "como/util/ResourceBundle.h"
#include "como/io/CFileInputStream.h"
#include "como.io.IInputStream.h"
#include "como/util/CProperties.h"
#include "como.util.IProperties.h"
#include <string>
#include <unistd.h>
#include <vector>

using como::util::E_MISSING_RESOURCE_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::io::CFileInputStream;
using como::io::IID_IInputStream;
using como::io::IInputStream;
using como::util::CProperties;
using como::util::IID_IProperties;
using como::util::IProperties;

namespace como {
namespace util {

namespace {

/** The path a name stands for under a directory: what java writes with dots
 * is written here with them as well, and they stand for the path. */
String PathOf(
    /* [in] */ const String& directory,
    /* [in] */ const String& name)
{
    std::string path = directory.string();
    if (path.empty() || path[path.size() - 1] != '/') {
        path += '/';
    }
    for (Integer i = 0; i < name.GetLength(); i++) {
        Char c = name.GetChar(i);
        // What java writes with dots stands for the path here, so a name with
        // a package in it is a name below the directory.
        path += (c == U'.') ? '/' : (char)c;
    }
    path += ".properties";
    return String(path.c_str());
}

/** Whether a file stands at the path given. */
Boolean StandsAt(
    /* [in] */ const String& path)
{
    return 0 == ::access(path.string(), F_OK);
}

}  // namespace

ECode ResourceBundle::GetString(
    /* [in] */ const String& key,
    /* [out] */ String& value)
{
    value = String();
    if (key.IsNull()) {
        return E_NULL_POINTER_EXCEPTION;
    }
    // What this bundle holds is asked first, then each parent in turn: the
    // first that answers is the text.
    for (ResourceBundle* one = this; one != nullptr; one = one->mParent.Get()) {
        String held;
        ECode ec = one->HandleGet(key, held);
        if (FAILED(ec)) {
            return ec;
        }
        if (!held.IsNull()) {
            value = held;
            return NOERROR;
        }
    }
    return E_MISSING_RESOURCE_EXCEPTION;
}

ECode ResourceBundle::GetString(
    /* [in] */ const String& key,
    /* [in] */ const String& defaultValue,
    /* [out] */ String& value)
{
    value = String();
    ECode ec = GetString(key, value);
    if (ec == E_MISSING_RESOURCE_EXCEPTION) {
        value = defaultValue;
        return NOERROR;
    }
    return ec;
}

Boolean ResourceBundle::ContainsKey(
    /* [in] */ const String& key)
{
    String value;
    return SUCCEEDED(GetString(key, value));
}

AutoPtr<ResourceBundle> ResourceBundle::GetParent()
{
    return mParent;
}

void ResourceBundle::SetParent(
    /* [in] */ ResourceBundle* parent)
{
    mParent = parent;
}

AutoPtr<ResourceBundle> ResourceBundle::GetBundle(
    /* [in] */ const String& baseName,
    /* [in] */ const String& language,
    /* [in] */ const String& country,
    /* [in] */ const String& directory)
{
    // The names tried, from the least to the most particular: what is built
    // along the way is the chain of parents, so that the most particular
    // stands on top of the broader ones.
    std::vector<String> names;
    names.push_back(baseName);
    if (!language.IsNull() && language.GetLength() > 0) {
        names.push_back(baseName + String("_") + language);
        if (!country.IsNull() && country.GetLength() > 0) {
            names.push_back(baseName + String("_") + language + String("_") + country);
        }
    }

    AutoPtr<ResourceBundle> built;
    for (size_t i = 0; i < names.size(); i++) {
        String path = PathOf(directory, names[i]);
        if (!StandsAt(path)) {
            continue;
        }
        AutoPtr<PropertyResourceBundle> one = PropertyResourceBundle::FromFile(path);
        if (one == nullptr) {
            continue;
        }
        // What stood before is this one's parent: the broader locale is where
        // this one falls back to.
        one->SetParent(built.Get());
        built = one;
    }
    return built;
}

//-------------------------------------------------------------------------
// The bundle read out of a properties file.
//-------------------------------------------------------------------------

AutoPtr<PropertyResourceBundle> PropertyResourceBundle::FromFile(
    /* [in] */ const String& path)
{
    if (!StandsAt(path)) {
        return nullptr;
    }
    AutoPtr<IInputStream> input;
    if (FAILED(CFileInputStream::New(path, IID_IInputStream, (IInterface**)&input))) {
        return nullptr;
    }
    AutoPtr<IProperties> pairs;
    if (FAILED(CProperties::New(IID_IProperties, (IInterface**)&pairs))) {
        return nullptr;
    }
    if (FAILED(pairs->Load(input.Get()))) {
        return nullptr;
    }
    AutoPtr<PropertyResourceBundle> made = new PropertyResourceBundle();
    made->mPairs = pairs;
    return made;
}

ECode PropertyResourceBundle::HandleGet(
    /* [in] */ const String& key,
    /* [out] */ String& value)
{
    value = String();
    if (mPairs == nullptr) {
        return NOERROR;
    }
    // What the file does not hold is answered as nothing, which is what lets
    // the parent be asked.
    return mPairs->GetProperty(key, value);
}

}  // namespace util
}  // namespace como
