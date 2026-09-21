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

#ifndef COMO_IO_READER_H_
#define COMO_IO_READER_H_

#include "como/core/SyncObject.h"
#include "como.core.IAutoCloseable.h"
#include "como.core.ISynchronize.h"
#include "como.io.ICloseable.h"
#include "como.io.IReader.h"

using como::core::IAutoCloseable;
using como::core::ISynchronize;
using como::core::SyncObject;

namespace como {
namespace io {

/**
 * The COMO counterpart of java.io.Reader: an abstract class for reading
 * character streams. The only methods a subclass has to implement are
 * Read(Array<Char>, Integer, Integer, Integer) and Close(); everything else
 * is expressed in terms of them.
 */
class COM_PUBLIC Reader
    : public SyncObject
    , public IReader
    , public ICloseable
    , public IAutoCloseable
{
protected:
    virtual ~Reader();

    COMO_INTERFACE_DECL();

    ECode Constructor();

    ECode Constructor(
        /* [in] */ ISynchronize* lock);

    ECode Read(
        /* [out] */ Integer& c) override;

    ECode Read(
        /* [out] */ Array<Char>& buffer,
        /* [out] */ Integer& number) override;

    ECode Skip(
        /* [in] */ Long count,
        /* [out] */ Long& number) override;

    ECode IsReady(
        /* [out] */ Boolean& ready) override;

    ECode IsMarkSupported(
        /* [out] */ Boolean& supported) override;

    ECode Mark(
        /* [in] */ Integer readAheadLimit) override;

    ECode Reset() override;

    using IReader::Read;

protected:
    ISynchronize* mLock;

private:
    Array<Char> mSkipBuffer;

    static constexpr Integer MAX_SKIP_BUFFER_SIZE = 8192;
};

}  // namespace io
}  // namespace como

#endif  // COMO_IO_READER_H_
