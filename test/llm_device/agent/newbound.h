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

#ifndef __COMO_TEST_LLM_DEVICE_NEW_BOUND_H__
#define __COMO_TEST_LLM_DEVICE_NEW_BOUND_H__

// The constructors this bridge can name at compile time.
//
// A component that names a coclass also writes, for every constructor it
// has, a New that takes what that constructor takes. That is how anything
// calling from C++ makes one of its objects, and it is the whole of what
// anybody needs to know: the New says the types, and the compiler checks
// them. Reaching for a constructor through its metadata instead - asking it
// what it takes, building a list of what it was told, and having the
// runtime hand that list to the class object - is a second way of saying
// the same thing, and a worse one: nothing checks it, and two of the slots
// in it are not the caller's to fill (see CreateObjectWithArguments). Those
// two are why this file exists.
//
// So the coclasses whose prototypes cdlc wrote for this bridge are made
// through their own New, and the rest are still made through their metadata
// exactly as they were: what is bound here is a handful, and everything a
// bridge meets on a device it has never seen cannot be. That is the trade -
// a caller gets the checked way where it can be checked, and loses nothing
// where it cannot.

#include "mcpbridge.h"

namespace llmdevice {

/**
 * Make an object through the New this bridge was compiled against, if there
 * is one for this coclass and it takes exactly what the metadata says this
 * constructor takes.
 *
 * params is everything the metadata lists for the constructor, and howMany
 * is that number less the two the runtime fills in itself; specs is what
 * the caller gave, one per parameter, nullptr where it gave nothing - which
 * is how any of this reaches here from text.
 *
 * Whether one of them was asked is answered separately from what it
 * answered: asked-and-refused has to be told apart from never asked,
 * because only the second one means the metadata way is still worth trying.
 */
ECode MakeThroughBoundNew(
    /* [in] */ const std::string& coclassName,
    /* [in] */ const std::vector<ParamView>& params,
    /* [in] */ size_t howMany,
    /* [in] */ const std::vector<const Json*>& specs,
    /* [out] */ IInterface** object,
    /* [out] */ bool* asked);

/**
 * How many constructors are bound here, and how many times one of them has
 * been asked: what this bridge can name without metadata, and how often it
 * did.
 */
int BoundConstructorNumber();
int BoundAskNumber();

} // namespace llmdevice

#endif // __COMO_TEST_LLM_DEVICE_NEW_BOUND_H__
