cmake_minimum_required(VERSION 3.16.3)
project(StressTest CXX)

# This directory is built only when COMO_WITH_STRESS_TEST is set: a soak test
# is not something the functional run should be waiting for. See
# tools/runStressTest.sh, which is what sets it and starts the run.
set(STRESS_SRC_DIR ${TEST_SRC_DIR}/stress)
set(STRESS_OBJ_DIR ${TEST_OBJ_DIR}/stress)

include_directories(. ./src
    ${INC_DIR}
    ${STRESS_OBJ_DIR}
)

set(SOURCES
    src/StressCommon.cpp
    src/StressConcurrency.cpp
    src/StressRandom.cpp
    src/StressReflection.cpp
    src/StressScenarios.cpp
    src/StressRuntime.cpp
    src/StressCorelib.cpp
    src/StressRuntimeUtils.cpp
    src/stressMain.cpp
)
set(GENERATED_SOURCES
    ${STRESS_OBJ_DIR}/RPCTestUnit.cpp
    ${STRESS_OBJ_DIR}/libcore.cpp
)

IMPORT_LIBRARY(comort.so)
IMPORT_LIBRARY(libservicemanager.so)
IMPORT_LIBRARY(libcore.so)

add_executable(stressTest ${SOURCES} ${GENERATED_SOURCES})

add_dependencies(stressTest RPCTestUnit libservicemanager libcore)

target_link_libraries(stressTest comort.so libservicemanager.so libcore.so pthread)

# The client side of the component the soak test calls into, generated the same
# way the RPC tests get theirs.
add_custom_command(OUTPUT ${STRESS_OBJ_DIR}/RPCTestUnit.cpp
    COMMAND "$ENV{CDLC}" -gen -mode-client -d ${STRESS_OBJ_DIR} -metadata-so "${BIN_DIR}/RPCTestUnit.so"
    DEPENDS "${BIN_DIR}/RPCTestUnit.so"
)

# And the client side of libcore: the soak test is meant to cover the whole
# runtime and not only the channel, and the collections, the text, the numbers
# and the concurrency are in there.
add_custom_command(OUTPUT ${STRESS_OBJ_DIR}/libcore.cpp
    COMMAND "$ENV{CDLC}" -gen -mode-client -split -d ${STRESS_OBJ_DIR} -metadata-so "${BIN_DIR}/libcore.so"
    DEPENDS "${BIN_DIR}/libcore.so" "$ENV{CDLC}"
)

COPY(stressTest ${STRESS_OBJ_DIR}/stressTest ${BIN_DIR})

############################################
install(TARGETS stressTest
        RUNTIME DESTINATION ${TARGET_INSTALL_DIR})
