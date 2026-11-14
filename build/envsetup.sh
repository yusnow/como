#!/bin/bash

function help()
{
cat <<EOF
- help:                     this screen.
- comotools:                Switch to build como tools.
- como_linux_x64:           Switch to build como for linux x64.
- como_linux_x64_asan:      Switch to build como for linux x64 with the address sanitizer.
- como_linux_x64_tsan:      Switch to build como for linux x64 with the thread sanitizer.
- como_linux_aarch64:       Switch to build como for linux aarch64.
- como_linux_riscv64:       Switch to build como for linux riscv64.
- como_linux_x32:           Switch to build como for linux x32.
- como_linux_aarch32:       Switch to build como for linux aarch32.
- como_linux_riscv32:       Switch to build como for linux riscv32.
- como_android_aarch64:     Switch to build como for android aarch64.
- como_openEuler_aarch64:   Switch to build como for openEuler aarch64.
- como_openEuler_riscv:     Switch to build como for openEuler RISC-V.
- debug:                    Switch to build debug version.
- release:                  Switch to build release version.
- build:                    Build source codes, as many jobs at a time as there are cores.
- build -j <n>:             Build source codes with n jobs at a time, for example build -j 8.
- build install:            Build source codes and install the building results.
- rebuild:                  Rebuild source codes.
- rebuild install:          Rebuild source codes and install the building results.
- clobber:                  Clean the building results and generated files of the current project.
- clobber all:              Clean all of the building results and generated files.
EOF
}

function check()
{
    if [ -z "$PRODUCT" ]; then
        echo "PRODUCT not defined, choose a target first, for example: como_linux_x64"
        return 1
    fi

    if [ -z "$PLATFORM" ]; then
        echo "PLATFORM not defined, choose a target first, for example: como_linux_x64"
        return 1
    fi

    return 0
}

function root()
{
    cd $ROOT
}

function out()
{
    if ! check; then
        return
    fi

    if [ "$PRODUCT" == "comotools" ]; then
        cd $HOST_OUT_PATH
    elif [ "$PRODUCT" == "como" ]; then
        cd $OUT_PATH
    fi
}

function bin()
{
    if ! check; then
        return
    fi

    if [ "$PRODUCT" == "comotools" ]; then
        cd $HOST_BIN_PATH
    elif [ "$PRODUCT" == "como" ]; then
        cd $BIN_PATH
    fi
}

function comotools()
{
    export PRODUCT=comotools
    export PLATFORM=linux
    export BUILD=$PRODUCT.$PLATFORM.$ARCH.$VERSION
    export HOST_OUT_PATH=$ROOT/out/host
    export HOST_BIN_PATH=$ROOT/bin/host
    if grep -qi "openEuler" /etc/os-release; then
        export ARCH=openEuler
    else
        export ARCH=x64
    fi

    if [ ! -d "$HOST_OUT_PATH" ]; then
        mkdir $HOST_OUT_PATH
    fi

    if [ ! -d "$HOST_BIN_PATH" ]; then
        mkdir $HOST_BIN_PATH
    fi

    cd $HOST_OUT_PATH

    if [ ! -f "$HOST_OUT_PATH/CMakeCache.txt" ]; then
        if [ "$VERSION" == "rls" ]; then
            BUILD_TYPE=Release
        else
            BUILD_TYPE=Debug
        fi
        cmake -DCMAKE_TOOLCHAIN_FILE="$ROOT/build/comotools_linux_x64.cmake" -DCMAKE_BUILD_TYPE=$BUILD_TYPE $ROOT
    fi
}

function como_linux_common()
{
    export PRODUCT=como
    export PLATFORM=linux
    export BUILD=$PRODUCT.$PLATFORM.$ARCH.$VERSION

    # A build with a sanitizer in it is a different build: it gets its own
    # directory, so that switching to it and back does not rebuild the same
    # code twice with different flags.
    if [ -n "${COMO_SANITIZE:-}" ]; then
        # Several sanitizers at once are written "address,undefined". A comma
        # in the name of a directory is only asking for trouble, so it takes
        # dashes.
        export BUILD=$BUILD.${COMO_SANITIZE//,/-}
    fi

    # So is a build with the counters in it, for the same reason.
    if [ -n "${COMO_COVERAGE:-}" ]; then
        export BUILD=$BUILD.cov
    fi

    # So is a build with the function safety code in it - the timeouts of
    # COMO_FUNCTION_SAFETY - for the same reason.
    if [ -n "${COMO_FUNCTION_SAFETY:-}" ]; then
        export BUILD=$BUILD.fs
    fi

    # And so is the same code built at another optimization level: -O2 and -O3
    # are built to be compared with -Os, and compiling one over the other would
    # make both useless.
    if [ -n "${COMO_OPT:-}" ]; then
        export BUILD=$BUILD.$(echo "${COMO_OPT#-}" | tr 'A-Z' 'a-z')
    fi

    # A build with another compiler in it is a build of its own too: the same
    # sources through a second front end is how a difference between what the
    # code says and what one compiler makes of it gets found.
    if [ -n "${COMO_CC:-}" ]; then
        export BUILD=$BUILD.$(basename "${COMO_CC}" | tr -d '0-9.' )
    fi

    export OUT_PATH=$ROOT/out/target/$BUILD
    export BIN_PATH=$ROOT/bin/target/$BUILD
    export DATA_PATH=$ROOT/data
    export LIB_PATH=$BIN_PATH
    export COMORT_PATH=$BIN_PATH/comort.so
    export CLASS_PATH=$BIN_PATH/libcore.so
    export COMO_ROOT=$ROOT
    export CDLC=$ROOT/tools/"$ARCH"/cdlc

    # to disable some config
    # export xxx=no_......
    export COMO_WITH_ICU=icu
    export COMO_WITH_RPC=rpc
    export COMO_WITH_MATH_BIG_NUMBER=bn

    if [ ! -d "$ROOT/out/target" ]; then
        mkdir $ROOT/out/target
    fi

    if [ ! -d "$OUT_PATH" ]; then
        mkdir $OUT_PATH
    fi

    if [ ! -d "$ROOT/bin/target" ]; then
        mkdir $ROOT/bin/target
    fi

    if [ ! -d "$BIN_PATH" ]; then
        mkdir $BIN_PATH
    fi

    cd $OUT_PATH

    if [ ! -f "$OUT_PATH/CMakeCache.txt" ]; then
        TOOLCHAIN_FILE="$ROOT/build/$PRODUCT"_"$PLATFORM".cmake
        if [ "$VERSION" == "rls" ]; then
            BUILD_TYPE=Release
        else
            BUILD_TYPE=Debug
        fi
        cmake -DCMAKE_TOOLCHAIN_FILE=$TOOLCHAIN_FILE -DCMAKE_BUILD_TYPE=$BUILD_TYPE $ROOT
    fi
}

function como_linux_x64()
{
    export ARCH=x64
    export COMO_SANITIZE=
    export COMO_OPT=
    como_linux_common
    export COMO_WITH_RPC=rpc
}

# The same sources at another optimization level. What is looked for here is a
# use of what the language leaves undefined that the optimizer is allowed to
# assume away: it says nothing at -O0 and it changes the answer, or crashes,
# once the code is optimized. The two levels are built into directories of
# their own (como.linux.x64.rls.o2 and .o3) so they can be run side by side
# with the release build.
function como_linux_x64_o2()
{
    export ARCH=x64
    export COMO_SANITIZE=
    export COMO_OPT=-O2
    export VERSION=rls
    como_linux_common
    export COMO_WITH_RPC=rpc
}

function como_linux_x64_o3()
{
    export ARCH=x64
    export COMO_SANITIZE=
    export COMO_OPT=-O3
    export VERSION=rls
    como_linux_common
    export COMO_WITH_RPC=rpc
}

# The same sources through clang, with the flags the gcc build uses. What is
# looked for is a place where the two disagree about code both accept: an
# extension one of them allows, a warning the other raises, or a construct the
# language leaves undefined that they read differently.
function como_linux_x64_clang()
{
    export ARCH=x64
    export COMO_SANITIZE=
    export COMO_OPT=
    export COMO_CC=/usr/bin/clang
    export COMO_CXX=/usr/bin/clang++
    export VERSION=rls
    como_linux_common
    export COMO_WITH_RPC=rpc
}

# The same build with a sanitizer compiled into it. -fsanitize reaches the
# compiler through $COMO_SANITIZE: see build/como_linux.cmake. Sanitizers are
# of no use without symbols, so these build the debug version.
function como_linux_x64_asan()
{
    export ARCH=x64
    export COMO_SANITIZE=address
    export VERSION=dbg
    como_linux_common
    export COMO_WITH_RPC=rpc
}

function como_linux_x64_tsan()
{
    export ARCH=x64
    export COMO_SANITIZE=thread
    export VERSION=dbg
    como_linux_common
    export COMO_WITH_RPC=rpc
}

# The address sanitizer and the undefined behaviour sanitizer in one build:
# what is written past the end of a block, and the arithmetic and the
# conversions the language leaves undefined. The two of them together find
# things neither finds alone - a wraparound that decides the size of a copy,
# for one.
function como_linux_x64_aubsan()
{
    export ARCH=x64
    export COMO_SANITIZE=address,undefined
    export VERSION=dbg
    como_linux_common
    export COMO_WITH_RPC=rpc
}

# The address and undefined behaviour sanitizers, and the function safety code
# - the timeouts of COMO_FUNCTION_SAFETY - compiled in. That code is in a
# build of its own because it is not in a build without it: `ThreadPoolChannelInvoke`
# is not even compiled, see como/runtime/rpc/CMakeLists.txt.
function como_linux_x64_aubsan_fs()
{
    export ARCH=x64
    export COMO_SANITIZE=address,undefined
    export VERSION=dbg
    export COMO_FUNCTION_SAFETY=enable
    como_linux_common
    export COMO_WITH_RPC=rpc
}

# The same thing with the counters of gcov compiled in. Coverage is a question
# about the code as it is written, so no sanitizer and no optimizing go with
# it, and the build directory says so.
function como_linux_x64_cov()
{
    export ARCH=x64
    export COMO_COVERAGE=1
    export VERSION=dbg
    como_linux_common
    export COMO_WITH_RPC=rpc
}

function como_linux_aarch64()
{
    export ARCH=aarch64
    como_linux_common
}

function como_linux_riscv64()
{
    export ARCH=riscv64
    como_linux_common
}

function como_linux_x32()
{
    export ARCH=x32
    como_linux_common
    export COMO_WITH_RPC=rpc
}

function como_linux_aarch32()
{
    export ARCH=aarch32
    como_linux_common
}

function como_linux_riscv32()
{
    export ARCH=riscv32
    como_linux_common
}

function como_android_aarch64()
{
    export PRODUCT=como
    export PLATFORM=android
    export ARCH=aarch64
    export BUILD=$PRODUCT.$PLATFORM.$ARCH.$VERSION
    export OUT_PATH=$ROOT/out/target/$BUILD
    export BIN_PATH=$ROOT/bin/target/$BUILD
    export DATA_PATH=
    export COMORT_PATH=$BIN_PATH/comort.so
    export CLASS_PATH=
    export COMO_ROOT=$ROOT


    # The host environment supports only x64
    export CDLC=$ROOT/tools/x64/cdlc

    export PATH=$PATH:$ROOT/toolchain/gcc/linux-x86/aarch64/aarch64-linux-android-4.9/bin

    if [ ! -d "$ROOT/out/target" ]; then
        mkdir $ROOT/out/target
    fi

    if [ ! -d "$OUT_PATH" ]; then
        mkdir $OUT_PATH
    fi

    if [ ! -d "$ROOT/bin/target" ]; then
        mkdir $ROOT/bin/target
    fi

    if [ ! -d "$BIN_PATH" ]; then
        mkdir $BIN_PATH
    fi

    cd $OUT_PATH

    if [ ! -f "$OUT_PATH/CMakeCache.txt" ]; then
        TOOLCHAIN_FILE="$ROOT/build/$PRODUCT"_"$PLATFORM"_"$ARCH.cmake"
        if [ "$VERSION" == "rls" ]; then
            BUILD_TYPE=Release
        else
            BUILD_TYPE=Debug
        fi
        cmake -DCMAKE_TOOLCHAIN_FILE=$TOOLCHAIN_FILE -DCMAKE_BUILD_TYPE=$BUILD_TYPE $ROOT
    fi
}

function como_openEuler_aarch64()
{
    export PRODUCT=como
    export PLATFORM=openEuler
    export ARCH=aarch64
    export BUILD=$PRODUCT.$PLATFORM.$ARCH.$VERSION
    export OUT_PATH=$ROOT/out/target/$BUILD
    export BIN_PATH=$ROOT/bin/target/$BUILD
    export DATA_PATH=
    export COMORT_PATH=$BIN_PATH/comort.so
    export CLASS_PATH=$BIN_PATH/libcore.so
    export CLASS_PATH=
    export COMO_ROOT=$ROOT

    export LIB_PATH=$BIN_PATH

    # to disable some config
    # export xxx=no_......
    export COMO_WITH_ICU=icu
    export COMO_WITH_RPC=rpc
    export COMO_WITH_MATH_BIG_NUMBER=bn

    # The host environment supports only x64
    export CDLC=$ROOT/tools/x64/cdlc

    export PATH=$PATH:$ROOT/prebuilt/aarch64-openeuler-linux/x86_64-openeulersdk-linux/usr/bin

    if [ ! -d "$ROOT/prebuilt/aarch64-openeuler-linux/x86_64-openeulersdk-linux/usr/bin" ]; then
        echo -n -e "The cross-compilation toolchain "
        echo -e "$ROOT/prebuilt/aarch64-openeuler-linux does not exist, Run GetPrebuilts.sh first.\n"
        # defined in /usr/include/sysexits.h
        # #define EX_CONFIG       78      /* configuration error */
        return 78
    fi

    if [ ! -d "$ROOT/out/target" ]; then
        mkdir $ROOT/out/target
    fi

    if [ ! -d "$OUT_PATH" ]; then
        mkdir $OUT_PATH
    fi

    if [ ! -d "$ROOT/bin/target" ]; then
        mkdir $ROOT/bin/target
    fi

    if [ ! -d "$BIN_PATH" ]; then
        mkdir $BIN_PATH
    fi

    cd $OUT_PATH

    if [ ! -f "$OUT_PATH/CMakeCache.txt" ]; then
        TOOLCHAIN_FILE="$ROOT/build/$PRODUCT"_"$PLATFORM"_"$ARCH.cmake"
        if [ "$VERSION" == "rls" ]; then
            BUILD_TYPE=Release
        else
            BUILD_TYPE=Debug
        fi
        cmake -DCMAKE_TOOLCHAIN_FILE=$TOOLCHAIN_FILE -DCMAKE_BUILD_TYPE=$BUILD_TYPE $ROOT
    fi
}

function como_openEuler_riscv()
{
    export PRODUCT=como
    export PLATFORM=openEuler
    export ARCH=riscv64
    export BUILD=$PRODUCT.$PLATFORM.$ARCH.$VERSION
    export OUT_PATH=$ROOT/out/target/$BUILD
    export BIN_PATH=$ROOT/bin/target/$BUILD
    export DATA_PATH=
    export COMORT_PATH=$BIN_PATH/comort.so
    export CLASS_PATH=
    export COMO_ROOT=$ROOT


    # The host environment supports only x64
    export CDLC=$ROOT/tools/x64/cdlc

    export PATH=$PATH:$ROOT/toolchain/gcc/linux-x86/riscv64/riscv-linux-openEuler/bin

    if [ ! -d "$ROOT/toolchain/gcc/linux-x86/riscv64/riscv-linux-openEuler/bin" ]; then
        echo -n -e "The cross-compilation toolchain "
        echo -e "$ROOT/toolchain/gcc/linux-x86/riscv64/riscv-linux-openEuler/bin does not exist.\n"
        # defined in /usr/include/sysexits.h
        # #define EX_CONFIG       78      /* configuration error */
        return 78
    fi

    if [ ! -d "$ROOT/out/target" ]; then
        mkdir $ROOT/out/target
    fi

    if [ ! -d "$OUT_PATH" ]; then
        mkdir $OUT_PATH
    fi

    if [ ! -d "$ROOT/bin/target" ]; then
        mkdir $ROOT/bin/target
    fi

    if [ ! -d "$BIN_PATH" ]; then
        mkdir $BIN_PATH
    fi

    cd $OUT_PATH

    if [ ! -f "$OUT_PATH/CMakeCache.txt" ]; then
        TOOLCHAIN_FILE="$ROOT/build/$PRODUCT"_"$PLATFORM"_"$ARCH.cmake"
        if [ "$VERSION" == "rls" ]; then
            BUILD_TYPE=Release
        else
            BUILD_TYPE=Debug
        fi
        cmake -DCMAKE_TOOLCHAIN_FILE=$TOOLCHAIN_FILE -DCMAKE_BUILD_TYPE=$BUILD_TYPE $ROOT
    fi
}

function debug()
{
    if [ "$VERSION" == "dbg" ]; then
        return
    fi

    echo "Change to debug version"
    export VERSION=dbg

    # There is nothing to build again until a target has been chosen; the
    # version just set is the one that target will build with.
    if [ -z "$PRODUCT" ]; then
        return
    fi

    if [ "$PRODUCT" == "comotools" ]; then
        rm -fr $HOST_OUT_PATH
        rm -fr $HOST_BIN_PATH
        comotools
    elif [ "$PRODUCT" == "como" ]; then
        if [ "$PLATFORM" == "linux" ] && [ "$ARCH" == "x64" ]; then
            rm -fr $OUT_PATH
            rm -fr $BIN_PATH
            como_linux_x64
        elif [ "$PLATFORM" == "android" ] && [ "$ARCH" == "aarch64" ]; then
            rm -fr $OUT_PATH
            rm -fr $BIN_PATH
            como_android_aarch64
        fi
    fi
}

function release()
{
    if [ "$VERSION" == "rls" ]; then
        return
    fi

    echo "Change to release version"
    export VERSION=rls

    # There is nothing to build again until a target has been chosen; the
    # version just set is the one that target will build with.
    if [ -z "$PRODUCT" ]; then
        return
    fi

    if [ "$PRODUCT" == "comotools" ]; then
        rm -fr $HOST_OUT_PATH
        rm -fr $HOST_BIN_PATH
        comotools
    elif [ "$PRODUCT" == "como" ]; then
        if [ "$PLATFORM" == "linux" ] && [ "$ARCH" == "x64" ]; then
            rm -fr $OUT_PATH
            rm -fr $BIN_PATH
            como_linux_x64
        elif [ "$PLATFORM" == "android" ] && [ "$ARCH" == "aarch64" ]; then
            rm -fr $OUT_PATH
            rm -fr $BIN_PATH
            como_android_aarch64
        fi
    fi
}

function build()
{
    if ! check; then
        return
    fi

    # How many jobs to run at a time: the number of cores unless -j says
    # otherwise, so that "build" alone already builds in parallel.
    local jobs=$(nproc 2>/dev/null)
    if [ -z "$jobs" ]; then
        jobs=1
    fi
    local args=()

    # -j <n> and -j<n> are taken here, everything else is handed to make as it
    # stands (install, a target name, ...), so that they may come in any order.
    while [ $# -gt 0 ]; do
        case "$1" in
            -j)
                if [ $# -lt 2 ] || ! [[ "$2" =~ ^[0-9]+$ ]] || [ "$2" -lt 1 ]; then
                    echo "build: -j takes the number of jobs to run at a time, for example: build -j 8"
                    return 1
                fi
                jobs=$2
                shift 2
                ;;
            -j[0-9]*)
                jobs=${1#-j}
                if [ "$jobs" -lt 1 ]; then
                    echo "build: -j takes the number of jobs to run at a time, for example: build -j 8"
                    return 1
                fi
                shift
                ;;
            *)
                args+=("$1")
                shift
                ;;
        esac
    done

    echo "Building $BUILD with -j$jobs"

    # The host build hands out the tools alone (cdlc and the like): there is no
    # runtime for the rest of a tree to be built against, so no ordering is
    # needed and everything can be made in one go.
    if [ "$PRODUCT" == "comotools" ]; then
        make -j"$jobs" "${args[@]}"
        return
    fi

    # Three steps rather than one, because the rest of the tree is built against
    # what the first two hand out, and a job that starts before they are done
    # stops on what it cannot find:
    #   cdl   writes _comointfs.h into $BIN_PATH/inc, and comoapi.h, comorpc.h,
    #         reflection.h and the rest of the runtime all include it;
    #   the libraries, because every component's metadata is read out of
    #         $BIN_PATH/libcore.so while the tree is being built.
    if ! make -j"$jobs" cdl || ! make -j"$jobs" libcore comort libentry libservicemanager; then
        echo "build: what the rest of the tree is built against could not be built"
        return 1
    fi

    make -j"$jobs" "${args[@]}"
}

function clobber()
{
    if [ "$1" == "all" ]; then
        if [ -d "$ROOT/out" ]; then
            cd $ROOT
            rm -fr $ROOT/out
            mkdir $ROOT/out
        fi

        if [ -d "$ROOT/bin" ]; then
            cd $ROOT
            rm -fr $ROOT/bin
            mkdir $ROOT/bin
        fi
    else
        if [ "$PRODUCT" == "comotools" ]; then
            rm -fr $HOST_OUT_PATH
            rm -fr $HOST_BIN_PATH
        elif [ "$PRODUCT" == "como" ]; then
            if [ "$PLATFORM" == "linux" ] && [ "$ARCH" == "x64" ]; then
                rm -fr $OUT_PATH
                rm -fr $BIN_PATH
            elif [ "$PLATFORM" == "android" ] && [ "$ARCH" == "aarch64" ]; then
                rm -fr $OUT_PATH
                rm -fr $BIN_PATH
            fi
        fi
    fi

    cd $ROOT/out
}

function rebuild()
{
    if ! check; then
        return
    fi

    clobber

    if [ "$PRODUCT" == "comotools" ]; then
        comotools
    elif [ "$PRODUCT" == "como" ]; then
        if [ "$PLATFORM" == "linux" ] && [ "$ARCH" == "x64" ]; then
            como_linux_x64
        elif [ "$PLATFORM" == "android" ] && [ "$ARCH" == "aarch64" ]; then
            como_android_aarch64
        fi
    fi

    build $@
}

function drop()
{
    if [ "$PLATFORM" == "android" ]; then
        $ROOT/build/$PLATFORM/drop.py $ROOT/build/$PLATFORM/mlist.json $@
    fi
}

function clean_drop()
{
    if [ "$PLATFORM" == "android" ]; then
        $ROOT/build/$PLATFORM/drop.py $ROOT/build/$PLATFORM/mlist.json clean
    fi
}

export ROOT="$( cd "$( dirname "${BASH_SOURCE[0]}" )/.." && pwd )"

if [ ! -d "$ROOT/out" ]; then
    mkdir $ROOT/out
fi

if [ ! -d "$ROOT/bin" ]; then
    mkdir $ROOT/bin
fi

if [ -z "${VERSION:-}" ]; then
    export VERSION=rls
fi

help
