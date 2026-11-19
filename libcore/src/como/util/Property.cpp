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

#include <atomic>
#include <map>
#include <mutex>
#include <utility>

#include <comoobjapi.h>

#include "como/util/CProperty.h"
#include "como/util/Property.h"

namespace como {
namespace util {

/**
 * The tables: one per (scope, owner), and one lock over all of them.
 *
 * Function-local statics rather than namespace-scope ones: they are made when
 * first asked for, they are one per loaded image, and they are the same tables
 * for every CProperty in this process. A process maps libcore.so once however
 * many language runtimes use it, which is what makes SCOPE_PROCESS the whole
 * program and not one runtime's copy of it.
 *
 * A scope is not one table but a family of them, keyed by an owner: the runtime
 * scope by the runtime's id (CoGetRuntimeID - the same id the runtime stamps
 * into object ids), the session scope by the session id, the other two by a
 * single owner each. That is what makes "one table per runtime" a property of
 * the key rather than of the code: a process with two runtimes has two owners
 * and therefore two tables, and nothing here changes.
 */
namespace {

const Integer SCOPE_COUNT = 4;

typedef std::map<std::string, AutoPtr<IInterface>> KeyTable;

/* (scope, owner) - the pair a table belongs to. */
typedef std::pair<Integer, Long> ScopeOwner;

std::map<ScopeOwner, KeyTable>& Tables()
{
    static std::map<ScopeOwner, KeyTable> tables;
    return tables;
}

std::mutex& TableLock()
{
    static std::mutex lock;
    return lock;
}

/*
 * Session ids, handed out once and never reused. 0 is not a session - it is
 * what a scope that is not the session scope answers for an owner - so the
 * counter starts at 1.
 */
std::atomic<Long>& Sessions()
{
    static std::atomic<Long> next(1);
    return next;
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

/*
 * The id of the runtime this code is running in. It is 0 until something calls
 * CoSetRuntimeID, which is the runtime's own business (it is what a runtime
 * stamps into the ids of the objects it makes).
 */
Long RuntimeOwner()
{
    Short id = 0;
    if (FAILED(CoGetRuntimeID(&id))) {
        return 0;
    }
    return (Long)id;
}

}  // namespace

COMO_INTERFACE_IMPL_1(Property, SyncObject, IProperty);

ECode Property::Constructor()
{
    /*
     * A session of its own, so that SCOPE_SESSION means "mine" without the
     * caller having to name one: a handle that wants to share what it puts
     * there hands the id out (GetOwnerId) or uses a session it made
     * (NewSession).
     */
    mSession = Sessions().fetch_add(1);
    return NOERROR;
}

Long Property::OwnerOf(
    /* [in] */ Integer scope)
{
    switch (scope) {
        case IProperty::SCOPE_PROCESS:
            return 0;
        case IProperty::SCOPE_RUNTIME:
        case IProperty::SCOPE_CONTEXT:
            /*
             * One runtime and one context per process today, so both answer the
             * runtime's id. When a runtime can have more than one context, the
             * context scope's owner becomes the context's own - the tables are
             * already keyed this way.
             */
            return RuntimeOwner();
        case IProperty::SCOPE_SESSION:
            return mSession;
        default:
            return 0;
    }
}

Boolean Property::KeyOf(
    /* [in] */ const String& key,
    /* [out] */ std::string& found)
{
    if (key.IsNull()) {
        return false;
    }

    /*
     * A name is the bytes the String holds, and not only those before the
     * first NUL: a key of three bytes with one of them 0 is a key of its own,
     * and the text before that 0 is another. Reading the name as a C string
     * would make the two one key, which is what this used to do.
     */
    const char *text = key.string();
    Integer bytes = key.GetByteLength();
    if ((nullptr == text) || (bytes <= 0)) {
        return false;
    }

    found.assign(text, (size_t)bytes);
    return true;
}

ECode Property::Set(
    /* [in] */ const String& key,
    /* [in] */ IInterface* value)
{
    return SetInOwner(IProperty::SCOPE_PROCESS, 0, key, value);
}

ECode Property::SetIn(
    /* [in] */ Integer scope,
    /* [in] */ const String& key,
    /* [in] */ IInterface* value)
{
    if (! KnownScope(scope)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    return SetInOwner(scope, OwnerOf(scope), key, value);
}

ECode Property::SetInOwner(
    /* [in] */ Integer scope,
    /* [in] */ Long owner,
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

        KeyTable& table = Tables()[ScopeOwner(scope, owner)];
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
    return GetInOwner(IProperty::SCOPE_PROCESS, 0, key, value);
}

ECode Property::GetIn(
    /* [in] */ Integer scope,
    /* [in] */ const String& key,
    /* [out] */ AutoPtr<IInterface>& value)
{
    if (! KnownScope(scope)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    return GetInOwner(scope, OwnerOf(scope), key, value);
}

ECode Property::GetInOwner(
    /* [in] */ Integer scope,
    /* [in] */ Long owner,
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

        std::map<ScopeOwner, KeyTable>::iterator table =
                Tables().find(ScopeOwner(scope, owner));
        if (table == Tables().end()) {
            return E_NOT_FOUND_EXCEPTION;
        }

        KeyTable::iterator it = table->second.find(wanted);
        if (it == table->second.end()) {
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
    return RemoveInOwner(IProperty::SCOPE_PROCESS, 0, key, removed);
}

ECode Property::RemoveIn(
    /* [in] */ Integer scope,
    /* [in] */ const String& key,
    /* [out] */ Boolean& removed)
{
    if (! KnownScope(scope)) {
        removed = false;
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    return RemoveInOwner(scope, OwnerOf(scope), key, removed);
}

ECode Property::RemoveInOwner(
    /* [in] */ Integer scope,
    /* [in] */ Long owner,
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

        std::map<ScopeOwner, KeyTable>::iterator table =
                Tables().find(ScopeOwner(scope, owner));
        if (table == Tables().end()) {
            return NOERROR;
        }

        KeyTable::iterator it = table->second.find(wanted);
        if (it == table->second.end()) {
            return NOERROR;
        }

        gone = it->second;
        table->second.erase(it);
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
    std::map<ScopeOwner, KeyTable> emptied;

    {
        std::lock_guard<std::mutex> guard(TableLock());
        emptied.swap(Tables());
    }

    return NOERROR;
}

ECode Property::ClearIn(
    /* [in] */ Integer scope)
{
    if (! KnownScope(scope)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    std::map<ScopeOwner, KeyTable> emptied;

    {
        std::lock_guard<std::mutex> guard(TableLock());

        std::map<ScopeOwner, KeyTable>::iterator table = Tables().begin();
        while (table != Tables().end()) {
            if (table->first.first == scope) {
                emptied[table->first].swap(table->second);
                table = Tables().erase(table);
            }
            else {
                ++table;
            }
        }
    }

    return NOERROR;
}

ECode Property::ClearInOwner(
    /* [in] */ Integer scope,
    /* [in] */ Long owner)
{
    if (! KnownScope(scope)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    KeyTable emptied;

    {
        std::lock_guard<std::mutex> guard(TableLock());

        std::map<ScopeOwner, KeyTable>::iterator table =
                Tables().find(ScopeOwner(scope, owner));
        if (table == Tables().end()) {
            return NOERROR;
        }

        emptied.swap(table->second);
        Tables().erase(table);
    }

    return NOERROR;
}

ECode Property::GetSize(
    /* [out] */ Integer& size)
{
    Integer total = 0;

    {
        std::lock_guard<std::mutex> guard(TableLock());

        std::map<ScopeOwner, KeyTable>::iterator table = Tables().begin();
        for (;  table != Tables().end();  ++table) {
            total += (Integer)table->second.size();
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

    Integer total = 0;

    {
        std::lock_guard<std::mutex> guard(TableLock());

        std::map<ScopeOwner, KeyTable>::iterator table = Tables().begin();
        for (;  table != Tables().end();  ++table) {
            if (table->first.first == scope) {
                total += (Integer)table->second.size();
            }
        }
    }

    size = total;
    return NOERROR;
}

ECode Property::GetSizeInOwner(
    /* [in] */ Integer scope,
    /* [in] */ Long owner,
    /* [out] */ Integer& size)
{
    if (! KnownScope(scope)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    std::lock_guard<std::mutex> guard(TableLock());

    std::map<ScopeOwner, KeyTable>::iterator table =
            Tables().find(ScopeOwner(scope, owner));
    size = (table == Tables().end()) ? 0 : (Integer)table->second.size();
    return NOERROR;
}

ECode Property::GetOwnerId(
    /* [in] */ Integer scope,
    /* [out] */ Long& owner)
{
    if (! KnownScope(scope)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    owner = OwnerOf(scope);
    return NOERROR;
}

ECode Property::NewSession(
    /* [out] */ Long& session)
{
    session = Sessions().fetch_add(1);
    return NOERROR;
}

}  // namespace util
}  // namespace como
