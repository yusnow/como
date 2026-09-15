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

#include "como/core/HardcodedSystemProperties.h"

namespace como {
namespace core {

// This table is read by System::StaticInitialize() while building the system
// property table, which happens from a library constructor (CONS_PROI_2,
// priority 1000). It therefore has to be initialized before that: with
// INIT_PROI_3 (priority 1500) the table was built from a not yet initialized
// array, so file.separator, line.separator and path.separator were silently
// never installed and every user was left to keep its own fallback. There is
// no dependency on other static data here, so priority 500 (the earliest one,
// already used by the runtime to initialize the String subsystem) is safe.
INIT_PROI_1 const String HardcodedSystemProperties::COMO_VERSION("0");

INIT_PROI_1 const String HardcodedSystemProperties::STATIC_PROPERTIES[3][2] = {
    {String("file.separator"), String("/")},
    {String("line.separator"), String("\n")},
    {String("path.separator"), String(":")},
};

}  // namespace core
}  // namespace como
