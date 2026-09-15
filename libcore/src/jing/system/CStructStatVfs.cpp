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

#include "jing/system/CStructStatVfs.h"

namespace jing {
namespace system {

COMO_INTERFACE_IMPL_1(CStructStatVfs, Object, IStructStatVfs);

COMO_OBJECT_IMPL(CStructStatVfs);

ECode CStructStatVfs::Constructor(
    /* [in] */ Long f_bsize,
    /* [in] */ Long f_frsize,
    /* [in] */ Long f_blocks,
    /* [in] */ Long f_bfree,
    /* [in] */ Long f_bavail,
    /* [in] */ Long f_files,
    /* [in] */ Long f_ffree,
    /* [in] */ Long f_favail,
    /* [in] */ Long f_fsid,
    /* [in] */ Long f_flag,
    /* [in] */ Long f_namemax)
{
    mBsize = f_bsize;
    mFrsize = f_frsize;
    mBlocks = f_blocks;
    mBfree = f_bfree;
    mBavail = f_bavail;
    mFiles = f_files;
    mFfree = f_ffree;
    mFavail = f_favail;
    mFsid = f_fsid;
    mFlag = f_flag;
    mNamemax = f_namemax;
    return NOERROR;
}

ECode CStructStatVfs::GetBsize(
    /* [out] */ Long* bsize)
{
    VALIDATE_NOT_NULL(bsize);
    *bsize = mBsize;
    return NOERROR;
}

ECode CStructStatVfs::GetFrsize(
    /* [out] */ Long* frsize)
{
    VALIDATE_NOT_NULL(frsize);
    *frsize = mFrsize;
    return NOERROR;
}

ECode CStructStatVfs::GetBlocks(
    /* [out] */ Long* blocks)
{
    VALIDATE_NOT_NULL(blocks);
    *blocks = mBlocks;
    return NOERROR;
}

ECode CStructStatVfs::GetBfree(
    /* [out] */ Long* bfree)
{
    VALIDATE_NOT_NULL(bfree);
    *bfree = mBfree;
    return NOERROR;
}

ECode CStructStatVfs::GetBavail(
    /* [out] */ Long* bavail)
{
    VALIDATE_NOT_NULL(bavail);
    *bavail = mBavail;
    return NOERROR;
}

ECode CStructStatVfs::GetFiles(
    /* [out] */ Long* files)
{
    VALIDATE_NOT_NULL(files);
    *files = mFiles;
    return NOERROR;
}

ECode CStructStatVfs::GetFfree(
    /* [out] */ Long* ffree)
{
    VALIDATE_NOT_NULL(ffree);
    *ffree = mFfree;
    return NOERROR;
}

ECode CStructStatVfs::GetFavail(
    /* [out] */ Long* favail)
{
    VALIDATE_NOT_NULL(favail);
    *favail = mFavail;
    return NOERROR;
}

ECode CStructStatVfs::GetFsid(
    /* [out] */ Long* fsid)
{
    VALIDATE_NOT_NULL(fsid);
    *fsid = mFsid;
    return NOERROR;
}

ECode CStructStatVfs::GetFlag(
    /* [out] */ Long* flag)
{
    VALIDATE_NOT_NULL(flag);
    *flag = mFlag;
    return NOERROR;
}

ECode CStructStatVfs::GetNamemax(
    /* [out] */ Long* namemax)
{
    VALIDATE_NOT_NULL(namemax);
    *namemax = mNamemax;
    return NOERROR;
}

}  // namespace system
}  // namespace jing
