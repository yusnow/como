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

#ifndef COMO_IO_BYTEORDER_H_
#define COMO_IO_BYTEORDER_H_

#include "como/core/SyncObject.h"
#include "como.io.IByteOrder.h"

using como::core::SyncObject;

namespace como {
namespace io {

// The two orders are named nowhere else: the header of this class is handed out
// with the library, and a release build of the library hides what is not
// written COM_PUBLIC, so what asks for an order from outside is answered with
// nothing at all in that build unless the class is written so here.
class COM_PUBLIC ByteOrder : public SyncObject, public IByteOrder {
public:
    COMO_INTERFACE_DECL();

    static AutoPtr<IByteOrder> Order();

    ECode ToString(
        /* [out] */ String& desc) override;

    static AutoPtr<IByteOrder> GetBIG_ENDIAN();

    static AutoPtr<IByteOrder> GetLITTLE_ENDIAN();

private:
    ByteOrder(
        /* [in] */ const String& name);

private:
    String mName;
};

inline ByteOrder::ByteOrder(
    /* [in] */ const String& name)
    : mName(name) {}

}  // namespace io
}  // namespace como

#endif  // COMO_IO_BYTEORDER_H_
