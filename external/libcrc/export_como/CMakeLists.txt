project (LibCRC)

SET(LibCRC_SOURCE_FILES
    ../src/crc8.c
    ../src/crc16.c
    ../src/crc32.c
    ../src/crc64.c
    ../src/crcccitt.c
    ../src/crcdnp.c
    ../src/crckrmit.c
    ../src/crcsick.c
    ../src/nmea-chk.c
)

SET(LibCRC_INCLUDE_FILES
    ../include/checksum.h
)

include_directories(
    ../include
)

add_library(LibCRC ${LibCRC_SOURCE_FILES} ${LibCRC_INCLUDE_FILES})

# Make sure the compiler can find include files for our library
# when other libraries or executables link to LibCRC
target_include_directories(LibCRC PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

#
# The two lookup tables that crc32.c and crc64.c include are built by the prc
# program in precalc/, which upstream's own Makefile runs by hand. This build
# had no such step, so a clean check out failed here with
# "fatal error: ../tab/gentab32.inc: No such file or directory" and stopped the
# whole tree - the tables are not kept in the repository (tab/*.inc is ignored).
# The rules below make them part of the build, from the program that builds
# them and with the same flag upstream builds it with.
#
SET(LibCRC_GENERATOR_FILES
    ../precalc/precalc.c
    ../precalc/crc32_table.c
    ../precalc/crc64_table.c
)

SET(LibCRC_TAB_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../tab)

add_executable(LibCRCGenTables ${LibCRC_GENERATOR_FILES})

# The tables are what the program makes of a char, and upstream builds it with
# -funsigned-char for that reason.
#
# It is a tool of the build, not a part of what is built: it runs while the
# compiler is still working, so it cannot be made of the same sanitizer as the
# library. A thread sanitizer build of it refuses to start at all ("unexpected
# memory mapping"), and then the whole tree has no tables to build with.
target_compile_options(LibCRCGenTables PRIVATE -funsigned-char -fno-sanitize=all)
target_link_options(LibCRCGenTables PRIVATE -fno-sanitize=all)

# The tables are made from inside tab/, with the name of the file alone: what
# the program writes into its heading is the path it was given, and a path of
# this build's own would make the same table different from one build to the
# next for no reason.
add_custom_command(
    OUTPUT ${LibCRC_TAB_DIR}/gentab32.inc ${LibCRC_TAB_DIR}/gentab64.inc
    COMMAND $<TARGET_FILE:LibCRCGenTables> --crc32 gentab32.inc
    COMMAND $<TARGET_FILE:LibCRCGenTables> --crc64 gentab64.inc
    WORKING_DIRECTORY ${LibCRC_TAB_DIR}
    DEPENDS LibCRCGenTables
    COMMENT "Generating the CRC lookup tables"
)

add_custom_target(LibCRC_Tables DEPENDS
    ${LibCRC_TAB_DIR}/gentab32.inc
    ${LibCRC_TAB_DIR}/gentab64.inc
)

add_dependencies(LibCRC LibCRC_Tables)
