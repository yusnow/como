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
 * The tables, one per scope, and the one lock over them.
 *
 * Function-local statics rather than namespace-scope ones: they are made when
 * first asked for, they are one per loaded image, and they are the same tables
 * for every CProperty in this process. A process maps libcore.so once however
 * many language runtimes use it, which is what makes SCOPE_PROCESS the whole
 * program and not one runtime's copy of it.
 *
 * One lock for all three: a key is never moved between scopes, so nothing is
 * gained by three, and one keeps the "which scope does this name live in"
 * question from being answered twice.
 */
namespace {

const Integer SCOPE_COUNT = 3;

typedef std::map<std::string, AutoPtr<IInterface>> KeyTable;

KeyTable* Tables()
{
    static KeyTable tables[SCOPE_COUNT];
    return tables;
}

std::mutex& TableLock()
{
    static std::mutex lock;
    return lock;
}

/*
 * A scope that is one of IProperty's constants. Anything else is refused rather
 * than folded into zero: a caller that passed the wrong number wants to know.
 */
Boolean KnownScope(
    /* [in] */ Integer scope)
{
    return (scope >= 0) && (scope < SCOPE_COUNT);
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
    return SetIn(IProperty::SCOPE_PROCESS, key, value);
}

ECode Property::SetIn(
    /* [in] */ Integer scope,
    /* [in] */ const String& key,
    /* [in] */ IInterface* value)
{
    if (! KnownScope(scope)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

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

        KeyTable& table = Tables()[scope];
        KeyTable::iterator it = table.find(wanted);
        if (it == table.end()) {
            table[wanted] = value;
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
    return GetIn(IProperty::SCOPE_PROCESS, key, value);
}

ECode Property::GetIn(
    /* [in] */ Integer scope,
    /* [in] */ const String& key,
    /* [out] */ AutoPtr<IInterface>& value)
{
    if (! KnownScope(scope)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    std::string wanted;
    if (! KeyOf(key, wanted)) {
        return E_NOT_FOUND_EXCEPTION;
    }

    AutoPtr<IInterface> found;

    {
        std::lock_guard<std::mutex> guard(TableLock());

        KeyTable& table = Tables()[scope];
        KeyTable::iterator it = table.find(wanted);
        if (it == table.end()) {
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
    return RemoveIn(IProperty::SCOPE_PROCESS, key, removed);
}

ECode Property::RemoveIn(
    /* [in] */ Integer scope,
    /* [in] */ const String& key,
    /* [out] */ Boolean& removed)
{
    removed = false;

    if (! KnownScope(scope)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    std::string wanted;
    if (! KeyOf(key, wanted)) {
        return NOERROR;
    }

    AutoPtr<IInterface> gone;

    {
        std::lock_guard<std::mutex> guard(TableLock());

        KeyTable& table = Tables()[scope];
        KeyTable::iterator it = table.find(wanted);
        if (it == table.end()) {
            return NOERROR;
        }

        gone = it->second;
        table.erase(it);
        removed = true;
    }

    return NOERROR;
}

ECode Property::Clear()
{
    /*
     * Emptied by swapping the tables out: what was in them is released after
     * the lock is dropped, one object at a time.
     */
    KeyTable emptied[SCOPE_COUNT];

    {
        std::lock_guard<std::mutex> guard(TableLock());
        for (Integer scope = 0;  scope < SCOPE_COUNT;  scope++) {
            emptied[scope].swap(Tables()[scope]);
        }
    }

    return NOERROR;
}

ECode Property::ClearIn(
    /* [in] */ Integer scope)
{
    if (! KnownScope(scope)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    KeyTable emptied;

    {
        std::lock_guard<std::mutex> guard(TableLock());
        emptied.swap(Tables()[scope]);
    }

    return NOERROR;
}

ECode Property::GetSize(
    /* [out] */ Integer& size)
{
    Integer total = 0;

    {
        std::lock_guard<std::mutex> guard(TableLock());
        for (Integer scope = 0;  scope < SCOPE_COUNT;  scope++) {
            total += (Integer)Tables()[scope].size();
        }
    }

    size = total;
    return NOERROR;
}

ECode Property::GetSizeIn(
    /* [in] */ Integer scope,
    /* [out] */ Integer& size)
{
    if (! KnownScope(scope)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    std::lock_guard<std::mutex> guard(TableLock());
    size = (Integer)Tables()[scope].size();
    return NOERROR;
}

}  // namespace util
}  // namespace como
