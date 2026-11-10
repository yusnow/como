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

#ifndef COMO_IO_SEQUENCEINPUTSTREAM_H_
#define COMO_IO_SEQUENCEINPUTSTREAM_H_

#include "como/io/InputStream.h"
#include "como.io.IInputStream.h"

namespace como {
namespace io {

/**
 * The COMO counterpart of java.io.SequenceInputStream: a stream that reads what
 * one stream holds and then what the next one holds, as if the two were one.
 *
 * What is read comes out of the first stream until it answers that nothing is
 * left, and from there out of the second. Each of them is closed as it runs out
 * - the second included, when what it holds has been read - and both of them
 * are closed when the join is closed, which is what java does with them as well.
 * A join that has been closed, or one whose streams have both run out, answers
 * the end: -1 from a read and nothing from Available.
 *
 * Two streams and not a run of them: java also takes a whole Enumeration of
 * streams, and this one does not - a caller with more than two joins them two
 * at a time, which is what java's own two-stream form does anyway.
 */
class COM_PUBLIC SequenceInputStream
    : public InputStream
{
public:
    COMO_INTERFACE_DECL();

    /**
     * Creates a stream that reads what first holds and then what second holds.
     *
     * Returns E_NULL_POINTER_EXCEPTION when either is not there.
     */
    ECode Constructor(
        /* [in] */ IInputStream* first,
        /* [in] */ IInputStream* second);

    ECode Read(
        /* [out] */ Integer& byte) override;

    ECode Read(
        /* [out] */ Array<Byte>& buffer,
        /* [out] */ Integer& number) override;

    ECode Read(
        /* [out] */ Array<Byte>& buffer,
        /* [in] */ Integer offset,
        /* [in] */ Integer size,
        /* [out] */ Integer& number) override;

    ECode Available(
        /* [out] */ Integer& number) override;

    ECode Close() override;

private:
    /** The stream that is being read, which is the first until it runs out. */
    IInputStream* Current();

    /**
     * Closes the stream being read and moves on to the one after it, which is
     * the second or, once that has run out too, nothing at all.
     *
     * Returns what closing it refused with, which is what java answers as well:
     * a stream that will not be closed stays the one being read.
     */
    ECode OnToTheNext();

    AutoPtr<IInputStream> mFirst;

    AutoPtr<IInputStream> mSecond;

    Boolean mOnSecond = false;
};

}  // namespace io
}  // namespace como

#endif  // COMO_IO_SEQUENCEINPUTSTREAM_H_
