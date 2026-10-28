#!/bin/sh
# Copies the sun.misc sources a probe needs out of an Android tree and rewrites
# their package, so that they can be compiled beside the probe.
#
#   ./repack.sh <android .../java/sun/misc> <output directory>
#
# The package has to be rewritten because sun.misc belongs to a JDK module: a file
# that says "package sun.misc;" cannot be compiled outside that module, whatever
# class path it is given.
set -e

FROM=${1:?the first argument is the directory holding the Android sun/misc sources}
TO=${2:?the second argument is the directory to copy them into}
PACKAGE=${PACKAGE:-and17.sun.misc}

mkdir -p "$TO/sun/misc"

for name in FDBigInteger FloatingDecimal DoubleConsts FloatConsts; do
    from="$FROM/$name.java"
    if [ ! -f "$from" ]; then
        echo "missing: $from" >&2
        exit 1
    fi
    sed 's/^package sun\.misc;/package '"$PACKAGE"';/' "$from" > "$TO/sun/misc/$name.java"
done

echo "copied four files into $TO/sun/misc, as package $PACKAGE"
echo "compile them together, then compile the probe against them:"
echo "  javac -d $TO $TO/sun/misc/*.java"
