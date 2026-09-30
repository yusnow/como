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

#include "gtest.h"

namespace como {

template<>
struct DeleteFunc<char*, false>
{
    inline void operator()(
        /* [in] */ char** data,
        /* [in] */ void* id)
    {}
};

}

namespace testing {

GTEST_API_ void InitGoogleTest(Array<String>& args)
{
    int argc = args.GetLength();

    /**
     * What gtest expects is the argv that main() is given: one longer than the
     * number of arguments, with nothing in the place after the last one. That
     * place is where it stops looking - it reads it to find out where the
     * arguments end, so an array that ends with the last argument is an array
     * it reads past, which is why an argument of ours (say --gtest_shuffle)
     * is enough to make it read a pointer that is nobody's.
     */
    Array<char*> argv(argc + 1);
    for (Integer i = 0; i < argc; i++) {
        argv[i] = const_cast<char*>(args[i].string());
    }
    argv[argc] = nullptr;

    testing::InitGoogleTest(&argc, argv.GetPayload());
}

}
