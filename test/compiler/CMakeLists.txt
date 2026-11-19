#=========================================================================
# Copyright (C) 2018 The C++ Component Model(COMO) Open Source Project
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#      http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
#=========================================================================

set(COMPILER_SRC_DIR ${TEST_SRC_DIR}/compiler)
set(COMPILER_OBJ_DIR ${TEST_OBJ_DIR}/compiler)

IMPORT_GTEST()

include_directories(
    ./
    ${INC_DIR}
    ${COMPILER_OBJ_DIR})

set(SOURCES
    CFoo.cpp
    CFooBar.cpp
    main.cpp)

set(GENERATED_SOURCES
    ${COMPILER_OBJ_DIR}/_CFoo.h
    ${COMPILER_OBJ_DIR}/_CFoo.cpp
    ${COMPILER_OBJ_DIR}/_Namespace1_Namespace2_Namespace3_CFooBar.h
    ${COMPILER_OBJ_DIR}/_Namespace1_Namespace2_Namespace3_CFooBar.cpp
    ${COMPILER_OBJ_DIR}/TestModule.h
    ${COMPILER_OBJ_DIR}/TestModulePub.cpp
    ${COMPILER_OBJ_DIR}/MetadataWrapper.cpp)

file(GLOB COMPONENT_CDL_SOURCES CONFIGURE_DEPENDS "${COMPILER_SRC_DIR}/*.cdl")

add_custom_command(
    OUTPUT
        ${GENERATED_SOURCES}
    COMMAND
        "$ENV{CDLC}"
        -gen
        -mode-component
        -i "${COMPILER_SRC_DIR}"
        -d ${COMPILER_OBJ_DIR}
        -c "${COMPILER_SRC_DIR}/Module.cdl"
    DEPENDS
        ${COMPONENT_CDL_SOURCES}
        "$ENV{CDLC}")

# Coclasses.cdl names two interfaces this module does not have (they are
# declared without a body), so the coclass CFooBar is given the index -1 for
# one of them - and -1 was read as an index into the component's interfaces,
# which is what made cdlc die on -mode-draftcode. Nothing of the draft is
# compiled; what this target keeps is that cdlc gets through it.
add_custom_target(cdlcDraftcodeOverAModuleThatNamesAnInterfaceItDoesNotHave ALL
    COMMAND
        "$ENV{CDLC}"
        -gen
        -mode-draftcode
        -i "${COMPILER_SRC_DIR}"
        -d ${COMPILER_OBJ_DIR}/draftcode
        -c "${COMPILER_SRC_DIR}/Module.cdl"
    COMMENT
        "cdlc -mode-draftcode over Module.cdl"
    VERBATIM)

# cdlc reads the metadata out of comort.so, so on a tree that is being built
# for the first time this has to wait for it - without this the target runs
# before comort.so exists and fails with "Load metadata from comort failed",
# which takes the whole build down with it.
add_dependencies(cdlcDraftcodeOverAModuleThatNamesAnInterfaceItDoesNotHave comort)

# A coclass that carries static methods - the reserved interface "Class" - has
# to be made without arguments: the static methods are reached through an object
# of it, and one whose every constructor takes arguments cannot be made at all.
# cdlc says so about such a coclass, and this target keeps it saying so: the
# module below has one coclass like that (CFoo), one that can be made without
# arguments (CBar) and one that carries no statics (CBaz), and what is asked is
# that exactly the first one is named.
add_custom_target(cdlcSaysACoclassWithStaticMethodsNeedsAConstructorTakingNone ALL
    COMMAND sh -c "'$ENV{CDLC}' -gen -mode-draftcode -i '${COMPILER_SRC_DIR}' -d '${COMPILER_OBJ_DIR}/staticcheck' -c '${COMPILER_SRC_DIR}/StaticModule.cdl' > '${COMPILER_OBJ_DIR}/staticcheck.txt' 2>&1; grep -q 'coclass \"CFoo\" carries static methods' '${COMPILER_OBJ_DIR}/staticcheck.txt' && ! grep -q 'coclass \"CBar\"' '${COMPILER_OBJ_DIR}/staticcheck.txt' && ! grep -q 'coclass \"CBaz\"' '${COMPILER_OBJ_DIR}/staticcheck.txt' || { echo 'what cdlc said about StaticModule.cdl:'; cat '${COMPILER_OBJ_DIR}/staticcheck.txt'; exit 1; }"
    COMMENT
        "cdlc says a coclass with static methods needs a constructor taking none"
    VERBATIM)

add_dependencies(cdlcSaysACoclassWithStaticMethodsNeedsAConstructorTakingNone comort)

IMPORT_LIBRARY(comort.so)

add_executable(testCompiler
    ${SOURCES}
    ${GENERATED_SOURCES})
target_link_libraries(testCompiler comort.so ${GTEST_LIBS})
add_dependencies(testCompiler comort)
