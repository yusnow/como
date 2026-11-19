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

#include <map>
#include <mutex>

#include "como/util/CProperty.h"
#include "como/util/Property.h"

namespace como {
namespace util {

/**
 * The one table, and the one lock.
 *
 * Function-local statics rather than namespace-scope ones: they are made when
 * first asked for, they are one per loaded image, and they are the same table
 * for every CProperty in this process. A process maps libcore.so once however
 * many language runtimes use it, which is what makes this process scope rather
 * than runtime scope.
 */
namespace {

std::map<std::string, AutoPtr<IInterface>>& Table()
{
    static std::map<std::string, AutoPtr<IInterface>> table;
    return table;
}

std::mutex& TableLock()
{
    static std::mutex lock;
    return lock;
}

}  // namespace

COMO_INTERFACE_IMPL_1(Property, SyncObject, IProperty);

ECode Property::Constructor()
{
    return NOERROR;
}

Boolean Property::KeyOf(
    /* [in] */ const String& key,
    /* [out] */ std::string& found)
{
    if (key.IsNull() || (key.GetLength() <= 0)) {
        return false;
    }

    const char *text = key.string();
    if (nullptr == text) {
        return false;
    }

    found.assign(text);
    return true;
}

ECode Property::Set(
    /* [in] */ const String& key,
    /* [in] */ IInterface* value)
{
    if (nullptr == value) {
        return E_POINTER_NULL_EXCEPTION;
    }

    std::string wanted;
    if (! KeyOf(key, wanted)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    /*
     * What the key had before, held until this function returns: the table's
     * reference to it goes away here, and the release that follows it runs
     * destructors - which must not happen with the table's lock held.
     */
    AutoPtr<IInterface> displaced;

    {
        std::lock_guard<std::mutex> guard(TableLock());

        std::map<std::string, AutoPtr<IInterface>>::iterator it =
                Table().find(wanted);
        if (it == Table().end()) {
            Table()[wanted] = value;
        }
        else {
            displaced = it->second;
            it->second = value;
        }
    }

    return NOERROR;
}

ECode Property::Get(
    /* [in] */ const String& key,
    /* [out] */ AutoPtr<IInterface>& value)
{
    std::string wanted;
    if (! KeyOf(key, wanted)) {
        return E_NOT_FOUND_EXCEPTION;
    }

    AutoPtr<IInterface> found;

    {
        std::lock_guard<std::mutex> guard(TableLock());

        std::map<std::string, AutoPtr<IInterface>>::iterator it =
                Table().find(wanted);
        if (it == Table().end()) {
            return E_NOT_FOUND_EXCEPTION;
        }

        // A reference for the caller, taken under the lock; nothing else is
        // done with it here.
        found = it->second;
    }

    value = found;
    return NOERROR;
}

ECode Property::Remove(
    /* [in] */ const String& key,
    /* [out] */ Boolean& removed)
{
    removed = false;

    std::string wanted;
    if (! KeyOf(key, wanted)) {
        return NOERROR;
    }

    AutoPtr<IInterface> gone;

    {
        std::lock_guard<std::mutex> guard(TableLock());

        std::map<std::string, AutoPtr<IInterface>>::iterator it =
                Table().find(wanted);
        if (it == Table().end()) {
            return NOERROR;
        }

        gone = it->second;
        Table().erase(it);
        removed = true;
    }

    return NOERROR;
}

ECode Property::Clear()
{
    /*
     * Emptied by swapping the table out: what was in it is released after the
     * lock is dropped, one object at a time.
     */
    std::map<std::string, AutoPtr<IInterface>> emptied;

    {
        std::lock_guard<std::mutex> guard(TableLock());
        emptied.swap(Table());
    }

    return NOERROR;
}

ECode Property::GetSize(
    /* [out] */ Integer& size)
{
    std::lock_guard<std::mutex> guard(TableLock());
    size = (Integer)Table().size();
    return NOERROR;
}

}  // namespace util
}  // namespace como
