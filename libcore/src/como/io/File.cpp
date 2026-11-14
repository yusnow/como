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
#include "como/core/CRuntimePermission.h"
#include "como/core/Math.h"
#include "como/core/StringUtils.h"
#include "como/core/System.h"
#include "como/io/CFile.h"
#include "como/io/DefaultFileSystem.h"
#include "como/io/DeleteOnExitHook.h"
#include "como/io/File.h"
#include "como/util/CArrayList.h"
#include "como/net/CURI.h"
#include "como.core.ICharSequence.h"
#include "como.core.ILong.h"
#include "como.security.IPermission.h"
#include "como.util.IList.h"
#include <comolog.h>
#include <cstdio>
#include <string>

using como::core::CoreUtils;
using como::core::CRuntimePermission;
using como::core::ICharSequence;
using como::core::IID_ICharSequence;
using como::core::IID_IComparable;
using como::core::ILong;
using como::core::ISecurityManager;
using como::core::Math;
using como::core::StringUtils;
using como::core::System;
using como::io::IID_ISerializable;
using como::net::CURI;
using como::net::IID_IURI;
using como::security::IID_IPermission;
using como::security::IPermission;
using como::util::CArrayList;
using como::util::IID_IList;
using como::util::IList;

using como::core::E_NULL_POINTER_EXCEPTION;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_3(File, SyncObject, IFile, ISerializable, IComparable);

AutoPtr<FileSystem> File::GetFS()
{
    static AutoPtr<FileSystem> FS = DefaultFileSystem::GetFileSystem();
    return FS;
}

Boolean File::IsInvalid()
{
    if (mStatus == PathStatus::UNKNOWN) {
        mStatus = (mPath.IndexOf(U'\0') < 0) ? PathStatus::CHECKED : PathStatus::INVALID;
    }
    return mStatus == PathStatus::INVALID;
}

ECode File::GetPrefixLength(
    /* [out] */ Integer& length)
{
    length = mPrefixLength;
    return NOERROR;
}

Char File::GetSeparatorChar()
{
    Char c;
    static const Char sSeparatorChar = (GetFS()->GetSeparator(&c), c);
    return sSeparatorChar;
}

ECode File::Constructor(
    /* [in] */ const String& pathname,
    /* [in] */ Integer prefixLength)
{
    // java tells a file of no path (which it refuses) from a file of the empty
    // path (which is the place the process stands in), and this tree's text
    // cannot: an empty text and no text at all are the same thing here. What
    // is done instead is the half that matters - nothing walks off a null
    // pointer when such a file is asked for its canonical path
    // (UnixFileSystem::Canonicalize0 refuses it; bug_hunting's testLlmDevice
    // found the walk). The empty path keeps working as it did, which
    // FileTest's HARMONY-3207 case pins.
    mPath = pathname;
    mPrefixLength = prefixLength;
    return NOERROR;
}

ECode File::Constructor(
    /* [in] */ const String& child,
    /* [in] */ IFile* parent)
{
    // Both halves are asked for before either is used, the way java answers.
    if (child.IsNull() || nullptr == parent) {
        return E_NULL_POINTER_EXCEPTION;
    }
    String ppath;
    parent->GetPath(ppath);
    GetFS()->Resolve(ppath, child, &mPath);
    parent->GetPrefixLength(mPrefixLength);
    return NOERROR;
}

ECode File::Constructor(
    /* [in] */ const String& pathname)
{
    if (pathname.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    FileSystem* fs = GetFS();
    fs->Normalize(pathname, &mPath);
    fs->PrefixLength(mPath, &mPrefixLength);
    return NOERROR;
}

ECode File::Constructor(
    /* [in] */ const String& parent,
    /* [in] */ const String& child)
{
    if (child.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    FileSystem* fs = GetFS();
    if (!parent.IsEmpty()) {
        String normPpath, normCpath;
        fs->Normalize(parent, &normPpath);
        fs->Normalize(child, &normCpath);
        fs->Resolve(normPpath, normCpath, &mPath);
    } else {
        fs->Normalize(child, &mPath);
    }
    fs->PrefixLength(mPath, &mPrefixLength);
    return NOERROR;
}

ECode File::Constructor(
    /* [in] */ IFile* parent,
    /* [in] */ const String& child)
{
    if (child.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    FileSystem* fs = GetFS();
    if (nullptr != parent) {
        String ppath;
        parent->GetPath(ppath);
        if (ppath.Equals("")) {
            String normPpath, normCpath;
            fs->GetDefaultParent(&normPpath);
            fs->Normalize(child, &normCpath);
            fs->Resolve(normPpath, normCpath, &mPath);
        } else {
            String normCpath;
            fs->Normalize(child, &normCpath);
            fs->Resolve(ppath, normCpath, &mPath);
        }
    } else {
        fs->Normalize(child, &mPath);
    }
    fs->PrefixLength(mPath, &mPrefixLength);
    return NOERROR;
}

ECode File::Constructor(
    /* [in] */ IURI* uri)
{
    // java/io/File.java:432 reads the uri first thing, so a null is a
    // NullPointerException and not a crash.
    if (nullptr == uri) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    Boolean absolute;
    if (uri->IsAbsolute(absolute), !absolute) {
        Logger::E("File", "URI is not absolute");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    Boolean opaque;
    if (uri->IsOpaque(opaque), opaque) {
        Logger::E("File", "URI is not hierarchical");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    String scheme;
    uri->GetScheme(scheme);
    if (scheme.IsNull() || !scheme.EqualsIgnoreCase("file")) {
        Logger::E("File", "URI scheme is not \"file\"");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    String authority;
    if (uri->GetAuthority(authority), !authority.IsNull()) {
        Logger::E("File", "URI has an authority component");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    String fragment;
    if (uri->GetFragment(fragment), !fragment.IsNull()) {
        Logger::E("File", "URI has a fragment component");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    String query;
    if (uri->GetQuery(query), !query.IsNull()) {
        Logger::E("File", "URI has a query component");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    String p;
    uri->GetPath(p);
    if (p.Equals("")) {
        Logger::E("File", "URI path component is empty");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    FileSystem* fs = GetFS();
    fs->FromURIPath(p, &p);
    if (GetSeparatorChar() != U'/') {
        p = p.Replace(U'/', GetSeparatorChar());
    }
    fs->Normalize(p, &mPath);
    fs->PrefixLength(mPath, &mPrefixLength);
    return NOERROR;
}

ECode File::GetName(
    /* [out] */ String& name)
{
    Integer index = mPath.LastIndexOf(GetSeparatorChar());
    if (index < mPrefixLength) {
        name = mPath.Substring(mPrefixLength);
    } else {
        name = mPath.Substring(index + 1);
    }
    return NOERROR;
}

ECode File::GetParent(
    /* [out] */ String& parent)
{
    Integer index = mPath.LastIndexOf(GetSeparatorChar());
    if (index < mPrefixLength) {
        if (mPrefixLength > 0 && mPath.GetLength() > mPrefixLength) {
            parent = mPath.Substring(0, mPrefixLength);
            return NOERROR;
        }
        parent = nullptr;
        return NOERROR;
    } else {
        parent = mPath.Substring(0, index);
        return NOERROR;
    }
}

ECode File::GetParentFile(
    /* [out] */ AutoPtr<IFile>& parent)
{
    String p;
    GetParent(p);
    if (p.IsNull()) {
        parent = nullptr;
        return NOERROR;
    }
    parent = nullptr;
    return CFile::New(p, mPrefixLength, IID_IFile, (IInterface**)&parent);
}

ECode File::GetPath(
    /* [out] */ String& path)
{
    path = mPath;
    return NOERROR;
}

ECode File::IsAbsolute(
    /* [out] */ Boolean& absolute)
{
    return GetFS()->IsAbsolute(this, &absolute);
}

ECode File::GetAbsolutePath(
    /* [out] */ String& path)
{
    return GetFS()->Resolve(this, &path);
}

ECode File::GetAbsoluteFile(
    /* [out] */ AutoPtr<IFile>& f)
{
    String absPath;
    GetAbsolutePath(absPath);
    Integer prefLen;
    GetFS()->PrefixLength(absPath, &prefLen);
    f = nullptr;
    return CFile::New(absPath, prefLen, IID_IFile, (IInterface**)&f);
}

ECode File::GetCanonicalPath(
    /* [out] */ String& path)
{
    if (IsInvalid()) {
        Logger::E("File", "Invalid file path");
        return E_IO_EXCEPTION;
    }
    FileSystem* fs = GetFS();
    String p;
    fs->Resolve(this, &p);
    return fs->Canonicalize(p, &path);
}

ECode File::GetCanonicalFile(
    /* [out] */ AutoPtr<IFile>& f)
{
    String canonPath;
    FAIL_RETURN(GetCanonicalPath(canonPath));
    Integer prefLen;
    GetFS()->PrefixLength(canonPath, &prefLen);
    f = nullptr;
    return CFile::New(canonPath, prefLen, IID_IFile, (IInterface**)&f);
}

String File::Slashify(
    /* [in] */ const String& path,
    /* [in] */ Boolean isDirectory)
{
    String p = path;
    if (GetSeparatorChar() != U'/') {
        p = p.Replace(GetSeparatorChar(), U'/');
    }
    if (!p.StartsWith("/")) {
        p = String("/") + p;
    }
    if (!p.EndsWith("/") && isDirectory) {
        p = p + "/";
    }
    return p;
}

/**
 * The characters that may stand in the path of a URI as they are: what
 * RFC 3986 calls unreserved and sub-delims, the ':' and '@' a path may
 * hold, and the '/' that holds its parts apart. Everything else - a space,
 * a '%', the rest of the punctuation, and every character that is not
 * ASCII - is written out as the bytes of it instead.
 */
static Boolean StandsOnItsOwnInThePathOfAUri(
    /* [in] */ Char c)
{
    if ((c >= U'a' && c <= U'z') || (c >= U'A' && c <= U'Z') ||
        (c >= U'0' && c <= U'9')) {
        return true;
    }
    switch (c) {
        case U'-':
        case U'.':
        case U'_':
        case U'~':
        case U'!':
        case U'$':
        case U'&':
        case U'\'':
        case U'(':
        case U')':
        case U'*':
        case U'+':
        case U',':
        case U';':
        case U'=':
        case U':':
        case U'@':
        case U'/':
            return true;
        default:
            return false;
    }
}

/**
 * A path written out the way it may stand in a URI: each character that
 * cannot stand there takes its place as the UTF-8 bytes of it, a '%' and
 * two hexadecimal digits for every byte, which is what java/net/URI.java
 * does with a path handed to it. The digits are the upper case ones it
 * writes ("%20" for a space, "%E2%82%AC" for the euro sign).
 */
static String QuotedForAUri(
    /* [in] */ const String& path)
{
    std::string quoted;
    for (Integer i = 0; i < path.GetLength(); i++) {
        Char c = path.GetChar(i);
        if (StandsOnItsOwnInThePathOfAUri(c)) {
            quoted += static_cast<char>(c);
            continue;
        }
        char bytes[8];
        Integer size = String::GetByteSize(c);
        String::WriteUTF8Bytes(bytes, c, size);
        for (Integer j = 0; j < size; j++) {
            char escape[4];
            unsigned int byte = static_cast<unsigned char>(bytes[j]);
            snprintf(escape, sizeof(escape), "%%%02X", byte);
            quoted += escape;
        }
    }
    return String(quoted.c_str(), static_cast<Integer>(quoted.length()));
}

ECode File::ToURL(
    /* [out] */ AutoPtr<IURL>& url)
{
    /**
     * Nothing serves IURL: como/net/IURL.cdl says as much of the methods
     * that would need an IURLConnection and a URLStreamHandler, neither of
     * which COMO has. So there is nothing there to hand over - and to say
     * that this was done while handing over nothing, which is what it used
     * to answer, is the one answer a caller cannot be given. It is refused
     * instead.
     */
    Logger::E("File", "toURL() is asked of a URL, and there is none to give");
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode File::ToURI(
    /* [out] */ AutoPtr<IURI>& id)
{
    /**
     * java/io/File.java hands the place over to URI as a path of the scheme
     * "file": what it hands over is this place made absolute, its separators
     * turned into '/' and a '/' put at its end when it is a directory, and
     * URI is what quotes it. Nothing straightens out the "." and ".." that
     * stand in the path, and nothing asks whether such a place is there.
     *
     * The scheme has no authority of its own, so what comes of it reads
     * "file:/the/path" and not "file:///the/path". A path that starts with
     * two slashes is one of those network paths, and two more are put in
     * front of it, as they are there.
     */
    AutoPtr<IFile> absolute;
    FAIL_RETURN(GetAbsoluteFile(absolute));

    Boolean isDirectory;
    FAIL_RETURN(absolute->IsDirectory(isDirectory));

    String path;
    FAIL_RETURN(absolute->GetPath(path));

    String sp = Slashify(path, isDirectory);
    if (sp.StartsWith("//")) {
        sp = String("//") + sp;
    }

    id = nullptr;
    return CURI::New(String("file:") + QuotedForAUri(sp), IID_IURI,
            (IInterface**)&id);
}

ECode File::CanRead(
    /* [out] */ Boolean& readable)
{
    AutoPtr<ISecurityManager> security = System::GetSecurityManager();
    if (nullptr != security) {
        FAIL_RETURN(security->CheckRead(mPath));
    }
    if (IsInvalid()) {
        readable = false;
        return NOERROR;
    }
    return GetFS()->CheckAccess(this, FileSystem::ACCESS_READ, &readable);
}

ECode File::CanWrite(
    /* [out] */ Boolean& writeable)
{
    AutoPtr<ISecurityManager> security = System::GetSecurityManager();
    if (nullptr != security) {
        FAIL_RETURN(security->CheckWrite(mPath));
    }
    if (IsInvalid()) {
        writeable = false;
        return NOERROR;
    }
    return GetFS()->CheckAccess(this, FileSystem::ACCESS_WRITE, &writeable);
}

ECode File::Exists(
    /* [out] */ Boolean& existed)
{
    AutoPtr<ISecurityManager> security = System::GetSecurityManager();
    if (nullptr != security) {
        FAIL_RETURN(security->CheckRead(mPath));
    }
    if (IsInvalid()) {
        existed = false;
        return NOERROR;
    }
    return GetFS()->CheckAccess(this, FileSystem::ACCESS_OK, &existed);
}

ECode File::IsDirectory(
    /* [out] */ Boolean& directory)
{
    AutoPtr<ISecurityManager> security = System::GetSecurityManager();
    if (nullptr != security) {
        FAIL_RETURN(security->CheckRead(mPath));
    }
    if (IsInvalid()) {
        directory = false;
        return NOERROR;
    }
    Integer attrs;
    GetFS()->GetBooleanAttributes(this, &attrs);
    directory = (attrs & FileSystem::BA_DIRECTORY) != 0;
    return NOERROR;
}

ECode File::IsFile(
    /* [out] */ Boolean& file)
{
    AutoPtr<ISecurityManager> security = System::GetSecurityManager();
    if (nullptr != security) {
        FAIL_RETURN(security->CheckRead(mPath));
    }
    if (IsInvalid()) {
        file = false;
        return NOERROR;
    }
    Integer attrs;
    GetFS()->GetBooleanAttributes(this, &attrs);
    file = (attrs & FileSystem::BA_REGULAR) != 0;
    return NOERROR;
}

ECode File::IsHidden(
    /* [out] */ Boolean& hidden)
{
    AutoPtr<ISecurityManager> security = System::GetSecurityManager();
    if (nullptr != security) {
        FAIL_RETURN(security->CheckRead(mPath));
    }
    if (IsInvalid()) {
        hidden = false;
        return NOERROR;
    }
    Integer attrs;
    GetFS()->GetBooleanAttributes(this, &attrs);
    hidden = (attrs & FileSystem::BA_HIDDEN) != 0;
    return NOERROR;
}

ECode File::LastModified(
    /* [out] */ Long& time)
{
    AutoPtr<ISecurityManager> security = System::GetSecurityManager();
    if (nullptr != security) {
        FAIL_RETURN(security->CheckRead(mPath));
    }
    if (IsInvalid()) {
        time = 0;
        return NOERROR;
    }
    return GetFS()->GetLastModifiedTime(this, &time);
}

ECode File::GetLength(
    /* [out] */ Long& len)
{
    AutoPtr<ISecurityManager> security = System::GetSecurityManager();
    if (nullptr != security) {
        FAIL_RETURN(security->CheckRead(mPath));
    }
    if (IsInvalid()) {
        len = 0;
        return NOERROR;
    }
    return GetFS()->GetLength(this, &len);
}

ECode File::CreateNewFile(
    /* [out] */ Boolean& succeeded)
{
    AutoPtr<ISecurityManager> security = System::GetSecurityManager();
    if (nullptr != security) {
        FAIL_RETURN(security->CheckWrite(mPath));
    }
    if (IsInvalid()) {
        Logger::E("File", "Invalid file path");
        return E_IO_EXCEPTION;
    }
    return GetFS()->CreateFileExclusively(mPath, &succeeded);
}

ECode File::Delete(
    /* [out] */ Boolean* succeeded)
{
    /**
     * Whether it was removed is only answered when it is asked for: the
     * contract gives succeeded a null default, and java's delete() answers a
     * boolean the caller may drop. A caller that only wants the file gone
     * must get it gone.
     */
    AutoPtr<ISecurityManager> security = System::GetSecurityManager();
    if (nullptr != security) {
        FAIL_RETURN(security->CheckDelete(mPath));
    }
    Boolean removed = false;
    if (IsInvalid()) {
        if (nullptr != succeeded) {
            *succeeded = false;
        }
        return NOERROR;
    }
    FAIL_RETURN(GetFS()->Delete(this, &removed));

    if (nullptr != succeeded) {
        *succeeded = removed;
    }
    return NOERROR;
}

ECode File::DeleteOnExit()
{
    AutoPtr<ISecurityManager> security = System::GetSecurityManager();
    if (nullptr != security) {
        FAIL_RETURN(security->CheckDelete(mPath));
    }
    if (IsInvalid()) {
        return NOERROR;
    }
    DeleteOnExitHook::Add(mPath);
    return NOERROR;
}

ECode File::List(
    /* [out, callee] */ Array<String>** files)
{
    VALIDATE_NOT_NULL(files);

    AutoPtr<ISecurityManager> security = System::GetSecurityManager();
    if (nullptr != security) {
        FAIL_RETURN(security->CheckRead(mPath));
    }
    if (IsInvalid()) {
        *files = new Array<String>(Array<String>::Null());
        return NOERROR;
    }
    return GetFS()->List(this, files);
}

ECode File::List(
    /* [in] */ IFilenameFilter* filter,
    /* [out, callee] */ Array<String>** files)
{
    VALIDATE_NOT_NULL(files);

    Array<String> names;
    Array<String>* namesHeld = nullptr;
    FAIL_RETURN(List(&namesHeld));
    if (nullptr != namesHeld) {
        names = *namesHeld;
        delete namesHeld;
    }
    if (names.IsNull() || nullptr == filter) {
        *files = new Array<String>(names);
        return NOERROR;
    }
    AutoPtr<IList> v;
    CArrayList::New(IID_IList, (IInterface**)&v);
    for (Integer i = 0; i < names.GetLength(); i++) {
        Boolean accepted;
        if (filter->Accept(this, names[i], accepted), accepted) {
            v->Add(CoreUtils::Box(names[i]));
        }
    }
    Array<ICharSequence*> seqs;
    Array<ICharSequence*>* seqsHeld = nullptr;
    v->ToArray(IID_ICharSequence, (Array<IInterface*>**)&seqsHeld);
    if (nullptr != seqsHeld) {
        seqs = *seqsHeld;
        delete seqsHeld;
    }
    *files = new Array<String>(CoreUtils::Unbox(seqs));
    return NOERROR;
}

ECode File::ListFiles(
    /* [out, callee] */ Array<IFile*>** files)
{
    VALIDATE_NOT_NULL(files);

    Array<String> ss;
    Array<String>* ssHeld = nullptr;
    FAIL_RETURN(List(&ssHeld));
    if (nullptr != ssHeld) {
        ss = *ssHeld;
        delete ssHeld;
    }
    if (ss.IsNull()) {
        *files = new Array<IFile*>(Array<IFile*>::Null());
        return NOERROR;
    }
    Integer n = ss.GetLength();
    Array<IFile*> fs(n);

    if (fs.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    for (Integer i = 0; i < n; i++) {
        AutoPtr<IFile> f;
        FAIL_RETURN(CFile::New(ss[i], this, IID_IFile, (IInterface**)&f));
        fs.Set(i, f);
    }
    *files = new Array<IFile*>(fs);
    return NOERROR;
}

ECode File::ListFiles(
    /* [in] */ IFilenameFilter* filter,
    /* [out, callee] */ Array<IFile*>** files)
{
    VALIDATE_NOT_NULL(files);

    Array<String> ss;
    Array<String>* ssHeld = nullptr;
    FAIL_RETURN(List(&ssHeld));
    if (nullptr != ssHeld) {
        ss = *ssHeld;
        delete ssHeld;
    }
    if (ss.IsNull()) {
        *files = new Array<IFile*>(Array<IFile*>::Null());
        return NOERROR;
    }
    AutoPtr<IList> v;
    CArrayList::New(IID_IList, (IInterface**)&v);
    for (Integer i = 0; i < ss.GetLength(); i++) {
        Boolean accepted;
        if (nullptr == filter || (filter->Accept(this, ss[i], accepted), accepted)) {
            AutoPtr<IFile> f;
            FAIL_RETURN(CFile::New(ss[i], this, IID_IFile, (IInterface**)&f));
            v->Add(f);
        }
    }
    return v->ToArray((Array<IInterface*>**)files);
}

ECode File::ListFiles(
    /* [in] */ IFileFilter* filter,
    /* [out, callee] */ Array<IFile*>** files)
{
    VALIDATE_NOT_NULL(files);

    Array<String> ss;
    Array<String>* ssHeld = nullptr;
    FAIL_RETURN(List(&ssHeld));
    if (nullptr != ssHeld) {
        ss = *ssHeld;
        delete ssHeld;
    }
    if (ss.IsNull()) {
        *files = new Array<IFile*>(Array<IFile*>::Null());
        return NOERROR;
    }
    AutoPtr<IList> v;
    FAIL_RETURN(CArrayList::New(IID_IList, (IInterface**)&v));
    for (Integer i = 0; i < ss.GetLength(); i++) {
        AutoPtr<IFile> f;
        FAIL_RETURN(CFile::New(ss[i], this, IID_IFile, (IInterface**)&f));
        Boolean accepted;
        if (nullptr == filter || (filter->Accept(f, accepted), accepted)) {
            v->Add(f);
        }
    }
    return v->ToArray((Array<IInterface*>**)files);
}

ECode File::Mkdir(
    /* [out] */ Boolean& succeeded)
{
    AutoPtr<ISecurityManager> security = System::GetSecurityManager();
    if (nullptr != security) {
        FAIL_RETURN(security->CheckWrite(mPath));
    }
    if (IsInvalid()) {
        succeeded = false;
        return NOERROR;
    }
    return GetFS()->CreateDirectory(this, &succeeded);
}

ECode File::Mkdirs(
    /* [out] */ Boolean& succeeded)
{
    Boolean existed;
    FAIL_RETURN(Exists(existed));
    if (existed) {
        succeeded = false;
        return NOERROR;
    }
    FAIL_RETURN(Mkdir(succeeded));
    if (succeeded) {
        return NOERROR;
    }
    AutoPtr<IFile> canonFile;
    ECode ec = GetCanonicalFile(canonFile);
    if (FAILED(ec)) {
        succeeded = false;
        return NOERROR;
    }

    AutoPtr<IFile> parent;
    canonFile->GetParentFile(parent);
    if (nullptr == parent) {
        succeeded = false;
        return NOERROR;
    }
    FAIL_RETURN(parent->Mkdirs(succeeded));
    if (!succeeded) {
        FAIL_RETURN(parent->Exists(existed));
        if (!existed) {
            succeeded = false;
            return NOERROR;
        }
    }
    return canonFile->Mkdir(succeeded);
}

ECode File::RenameTo(
    /* [in] */ IFile* dest,
    /* [out] */ Boolean& succeeded)
{
    if (nullptr == dest) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    AutoPtr<ISecurityManager> security = System::GetSecurityManager();
    if (nullptr != security) {
        FAIL_RETURN(security->CheckWrite(mPath));
        String dPath;
        dest->GetPath(dPath);
        FAIL_RETURN(security->CheckWrite(dPath));
    }
    if (IsInvalid() || From(dest)->IsInvalid()) {
        succeeded = false;
        return NOERROR;
    }
    return GetFS()->Rename(this, dest, &succeeded);
}

ECode File::SetLastModified(
    /* [in] */ Long time,
    /* [out] */ Boolean& succeeded)
{
    if (time < 0) {
        Logger::E("File", "Negative time");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    AutoPtr<ISecurityManager> security = System::GetSecurityManager();
    if (nullptr != security) {
        FAIL_RETURN(security->CheckWrite(mPath));
    }
    if (IsInvalid()) {
        succeeded = false;
        return NOERROR;
    }
    return GetFS()->SetLastModifiedTime(this, time, &succeeded);
}

ECode File::SetReadOnly(
    /* [out] */ Boolean& succeeded)
{
    AutoPtr<ISecurityManager> security = System::GetSecurityManager();
    if (nullptr != security) {
        FAIL_RETURN(security->CheckWrite(mPath));
    }
    if (IsInvalid()) {
        succeeded = false;
        return NOERROR;
    }
    return GetFS()->SetReadOnly(this, &succeeded);
}

ECode File::SetWritable(
    /* [in] */ Boolean writable,
    /* [in] */ Boolean ownerOnly,
    /* [out] */ Boolean& succeeded)
{
    AutoPtr<ISecurityManager> security = System::GetSecurityManager();
    if (nullptr != security) {
        FAIL_RETURN(security->CheckWrite(mPath));
    }
    if (IsInvalid()) {
        succeeded = false;
        return NOERROR;
    }
    return GetFS()->SetPermission(this, FileSystem::ACCESS_WRITE, writable, ownerOnly, &succeeded);
}

ECode File::SetWritable(
    /* [in] */ Boolean writable,
    /* [out] */ Boolean& succeeded)
{
    return SetWritable(writable, true, succeeded);
}

ECode File::SetReadable(
    /* [in] */ Boolean readable,
    /* [in] */ Boolean ownerOnly,
    /* [out] */ Boolean& succeeded)
{
    AutoPtr<ISecurityManager> security = System::GetSecurityManager();
    if (nullptr != security) {
        FAIL_RETURN(security->CheckWrite(mPath));
    }
    if (IsInvalid()) {
        succeeded = false;
        return NOERROR;
    }
    return GetFS()->SetPermission(this, FileSystem::ACCESS_READ, readable, ownerOnly, &succeeded);
}

ECode File::SetReadable(
    /* [in] */ Boolean readable,
    /* [out] */ Boolean& succeeded)
{
    return SetReadable(readable, true, succeeded);
}

ECode File::SetExecutable(
    /* [in] */ Boolean executable,
    /* [in] */ Boolean ownerOnly,
    /* [out] */ Boolean& succeeded)
{
    AutoPtr<ISecurityManager> security = System::GetSecurityManager();
    if (nullptr != security) {
        FAIL_RETURN(security->CheckWrite(mPath));
    }
    if (IsInvalid()) {
        succeeded = false;
        return NOERROR;
    }
    return GetFS()->SetPermission(this, FileSystem::ACCESS_EXECUTE, executable, ownerOnly,
                                  &succeeded);
}

ECode File::SetExecutable(
    /* [in] */ Boolean executable,
    /* [out] */ Boolean& succeeded)
{
    return SetExecutable(executable, true, succeeded);
}

ECode File::CanExecute(
    /* [out] */ Boolean& executable)
{
    AutoPtr<ISecurityManager> security = System::GetSecurityManager();
    if (nullptr != security) {
        FAIL_RETURN(security->CheckExec(mPath));
    }
    if (IsInvalid()) {
        executable = false;
        return NOERROR;
    }
    return GetFS()->CheckAccess(this, FileSystem::ACCESS_EXECUTE, &executable);
}

ECode File::ListRoots(
    /* [out, callee] */ Array<IFile*>** roots)
{
    return GetFS()->ListRoots(roots);
}

ECode File::GetTotalSpace(
    /* [out] */ Long& space)
{
    AutoPtr<ISecurityManager> security = System::GetSecurityManager();
    if (nullptr != security) {
        AutoPtr<IPermission> perm;
        FAIL_RETURN(CRuntimePermission::New(String("getFileSystemAttributes"), IID_IPermission,
                                            (IInterface**)&perm));
        FAIL_RETURN(security->CheckPermission(perm));
        FAIL_RETURN(security->CheckRead(mPath));
    }
    if (IsInvalid()) {
        space = 0;
        return NOERROR;
    }
    return GetFS()->GetSpace(this, FileSystem::SPACE_TOTAL, &space);
}

ECode File::GetFreeSpace(
    /* [out] */ Long& space)
{
    AutoPtr<ISecurityManager> security = System::GetSecurityManager();
    if (nullptr != security) {
        AutoPtr<IPermission> perm;
        FAIL_RETURN(CRuntimePermission::New(String("getFileSystemAttributes"), IID_IPermission,
                                            (IInterface**)&perm));
        FAIL_RETURN(security->CheckPermission(perm));
        FAIL_RETURN(security->CheckRead(mPath));
    }
    if (IsInvalid()) {
        space = 0;
        return NOERROR;
    }
    return GetFS()->GetSpace(this, FileSystem::SPACE_FREE, &space);
}

ECode File::GetUsableSpace(
    /* [out] */ Long& space)
{
    AutoPtr<ISecurityManager> security = System::GetSecurityManager();
    if (nullptr != security) {
        AutoPtr<IPermission> perm;
        FAIL_RETURN(CRuntimePermission::New(String("getFileSystemAttributes"), IID_IPermission,
                                            (IInterface**)&perm));
        FAIL_RETURN(security->CheckPermission(perm));
        FAIL_RETURN(security->CheckRead(mPath));
    }
    if (IsInvalid()) {
        space = 0;
        return NOERROR;
    }
    return GetFS()->GetSpace(this, FileSystem::SPACE_USABLE, &space);
}

ECode File::CreateTempFile(
    /* [in] */ const String& prefix,
    /* [in] */ const String& _suffix,
    /* [in] */ IFile* directory,
    /* [out] */ AutoPtr<IFile>& temp)
{
    if (prefix.GetLength() < 3) {
        Logger::E("File", "Prefix string too short");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    String suffix = _suffix;
    if (suffix.IsNull()) {
        suffix = ".tmp";
    }

    AutoPtr<IFile> tmpdir = directory;
    if (nullptr == tmpdir) {
        String dir;
        FAIL_RETURN(System::GetProperty("como.io.tmpdir", ".", dir));
        FAIL_RETURN(CFile::New(dir, IID_IFile, (IInterface**)&tmpdir));
    }

    Integer attrs;
    do {
        TempDirectory::GenerateFile(prefix, suffix, tmpdir, temp);
    } while (GetFS()->GetBooleanAttributes(temp, &attrs), (attrs & FileSystem::BA_EXISTS) != 0);

    String path;
    temp->GetPath(path);
    Boolean succeeded = false;
    if (GetFS()->CreateFileExclusively(path, &succeeded), !succeeded) {
        Logger::E("File", "Unable to create temporary file");
        return E_IO_EXCEPTION;
    }
    return NOERROR;
}

ECode File::CreateTempFile(
    /* [in] */ const String& prefix,
    /* [in] */ const String& suffix,
    /* [out] */ AutoPtr<IFile>& temp)
{
    return CreateTempFile(prefix, suffix, nullptr, temp);
}

ECode File::CompareTo(
    /* [in] */ IInterface* other,
    /* [out] */ Integer& result)
{
    // java/io/File.java:2070 hands pathname straight to fs.compare, which
    // reads f2.getPath() (UnixFileSystem.java:370). What is not there is
    // therefore answered with a NullPointerException there.
    IFile* that = IFile::Probe(other);
    if (nullptr == that) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    return GetFS()->Compare(this, that, &result);
}

ECode File::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& same)
{
    if (nullptr != obj && nullptr != IFile::Probe(obj)) {
        Integer result;
        CompareTo(obj, result);
        same = result == 0;
        return NOERROR;
    }
    same = false;
    return NOERROR;
}

ECode File::GetHashCode(
    /* [out] */ Long& hash)
{
    return GetFS()->GetHashCode(this, hash);
}

ECode File::ToString(
    /* [out] */ String& desc)
{
    return GetPath(desc);
}

//-------------------------------------------------------------------------

ECode File::TempDirectory::GenerateFile(
    /* [in] */ const String& prefix,
    /* [in] */ const String& suffix,
    /* [in] */ IFile* dir,
    /* [out] */ AutoPtr<IFile>& temp)
{
    Long n = Math::RandomLongInternal();
    if (n == ILong::MIN_VALUE) {
        n = 0;  // corner case
    } else {
        n = Math::Abs(n);
    }

    String name = prefix + StringUtils::ToString(n) + suffix;
    temp = nullptr;
    CFile::New(dir, name, IID_IFile, (IInterface**)&temp);
    String fName;
    Boolean invalid;
    if ((temp->GetName(fName), !name.Equals(fName)) || File::From(temp)->IsInvalid()) {
        Logger::E("File", "Unable to create temporary file");
        return E_IO_EXCEPTION;
    }
    return NOERROR;
}

}  // namespace io
}  // namespace como
