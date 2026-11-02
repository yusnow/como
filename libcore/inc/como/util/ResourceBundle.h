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

#ifndef COMO_UTIL_RESOURCEBUNDLE_H_
#define COMO_UTIL_RESOURCEBUNDLE_H_

#include "como.util.IProperties.h"
#include <comoobj.h>

namespace como {
namespace util {

/**
 * What answers the texts of a program in the language of its reader, the
 * counterpart of java's ResourceBundle: a bundle answers what it holds, and
 * what it does not hold is asked of its parent, which is the bundle of a
 * broader locale - so a text that is not translated where it was asked for is
 * answered in the language it falls back to.
 *
 * What a bundle is read out of is decided here and told straight: java looks
 * along the class path, and this tree has no class loader, so the bundle is
 * looked for in a directory the caller names. That is a decision of this
 * layer and not a fact of the format; a caller that keeps its bundles
 * elsewhere passes another directory.
 */
class COM_PUBLIC ResourceBundle
    : public Object
{
public:
    virtual ~ResourceBundle() = default;

    /**
     * Answers the text that stands for the key given, this bundle's own or its
     * parent's.
     *
     * Returns E_MISSING_RESOURCE_EXCEPTION when neither holds it (java's
     * MissingResourceException), and E_NULL_POINTER_EXCEPTION when the key is
     * not there.
     */
    ECode GetString(
        /* [in] */ const String& key,
        /* [out] */ String& value);

    /**
     * Answers the text that stands for the key given, or the text given when
     * no bundle in the chain holds it.
     */
    ECode GetString(
        /* [in] */ const String& key,
        /* [in] */ const String& defaultValue,
        /* [out] */ String& value);

    /** Answers whether this bundle or its parent holds the key given. */
    Boolean ContainsKey(
        /* [in] */ const String& key);

    /** The bundle this one falls back to, which may be nothing. */
    AutoPtr<ResourceBundle> GetParent();

    /**
     * Reads the bundle for the name and the place given out of the directory
     * given: the names tried are, in java's order, name_language_COUNTRY,
     * name_language and name, and the one that stands is the bundle while the
     * ones after it are its parents.
     *
     * Answers nothing when none of them stands in the directory. A name with
     * dots in it stands for a path under the directory, the way java's names
     * stand for packages.
     */
    static AutoPtr<ResourceBundle> GetBundle(
        /* [in] */ const String& baseName,
        /* [in] */ const String& language,
        /* [in] */ const String& country,
        /* [in] */ const String& directory);

protected:
    /** What this bundle answers of its own, which is where a bundle of a
     * concrete kind does its work. */
    virtual ECode HandleGet(
        /* [in] */ const String& key,
        /* [out] */ String& value) = 0;

    void SetParent(
        /* [in] */ ResourceBundle* parent);

private:
    AutoPtr<ResourceBundle> mParent;
};

/**
 * A bundle read out of a properties file, the counterpart of java's
 * PropertyResourceBundle: every line of the file that is a pair is a text the
 * bundle answers.
 */
class COM_PUBLIC PropertyResourceBundle
    : public ResourceBundle
{
public:
    /**
     * Reads the bundle that stands at the path given.
     *
     * Returns E_MISSING_RESOURCE_EXCEPTION when nothing stands there, and
     * whatever the reading answered when the file cannot be read as pairs.
     */
    static AutoPtr<PropertyResourceBundle> FromFile(
        /* [in] */ const String& path);

protected:
    ECode HandleGet(
        /* [in] */ const String& key,
        /* [out] */ String& value) override;

private:
    AutoPtr<IProperties> mPairs;
};

}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_RESOURCEBUNDLE_H_
