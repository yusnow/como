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
    src/StressScenarios.cpp
    src/stressMain.cpp
)
set(GENERATED_SOURCES
    ${STRESS_OBJ_DIR}/RPCTestUnit.cpp
)

IMPORT_LIBRARY(comort.so)
IMPORT_LIBRARY(libservicemanager.so)

add_executable(stressTest ${SOURCES} ${GENERATED_SOURCES})

add_dependencies(stressTest RPCTestUnit libservicemanager)

target_link_libraries(stressTest comort.so libservicemanager.so pthread)

# The client side of the component the soak test calls into, generated the same
# way the RPC tests get theirs.
add_custom_command(OUTPUT ${GENERATED_SOURCES}
    COMMAND "$ENV{CDLC}" -gen -mode-client -d ${STRESS_OBJ_DIR} -metadata-so "${BIN_DIR}/RPCTestUnit.so"
)

COPY(stressTest ${STRESS_OBJ_DIR}/stressTest ${BIN_DIR})

############################################
install(TARGETS stressTest
        RUNTIME DESTINATION ${TARGET_INSTALL_DIR})
