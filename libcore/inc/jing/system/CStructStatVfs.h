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

#ifndef JING_SYSTEM_CSTRUCTSTATVFS_H_
#define JING_SYSTEM_CSTRUCTSTATVFS_H_

#include "jing.system.IStructStatVfs.h"
#include "_jing_system_CStructStatVfs.h"
#include <comoobj.h>

namespace jing {
namespace system {

Coclass(CStructStatVfs), public Object, public IStructStatVfs {
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode Constructor(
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
        /* [in] */ Long f_namemax);

    ECode GetBsize(
        /* [out] */ Long* bsize) override;

    ECode GetFrsize(
        /* [out] */ Long* frsize) override;

    ECode GetBlocks(
        /* [out] */ Long* blocks) override;

    ECode GetBfree(
        /* [out] */ Long* bfree) override;

    ECode GetBavail(
        /* [out] */ Long* bavail) override;

    ECode GetFiles(
        /* [out] */ Long* files) override;

    ECode GetFfree(
        /* [out] */ Long* ffree) override;

    ECode GetFavail(
        /* [out] */ Long* favail) override;

    ECode GetFsid(
        /* [out] */ Long* fsid) override;

    ECode GetFlag(
        /* [out] */ Long* flag) override;

    ECode GetNamemax(
        /* [out] */ Long* namemax) override;

private:
    /** File system block size. */
    Long mBsize;

    /** Fundamental file system block size. */
    Long mFrsize;

    /** Total number of blocks on file system in units of f_frsize. */
    Long mBlocks;

    /** Total number of free blocks. */
    Long mBfree;

    /** Number of free blocks available to non-privileged process. */
    Long mBavail;

    /** Total number of file serial numbers. */
    Long mFiles;

    /** Total number of free file serial numbers. */
    Long mFfree;

    /** Number of free file serial numbers available to non-privileged process. */
    Long mFavail;

    /** File system ID. */
    Long mFsid;

    /** Bit mask of f_flag values. */
    Long mFlag;

    /** Maximum filename length. */
    Long mNamemax;
};

}  // namespace system
}  // namespace jing

#endif  // JING_SYSTEM_CSTRUCTSTATVFS_H_
