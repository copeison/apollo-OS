#!/bin/sh
# Cross-build ginna-powerkey for aarch64 against the ALARM rootfs (out/rootfs from tools/mkrootfs.sh,
# or SYSROOT=...). Output: out/ginna-powerkey (or OUT=...)
set -e
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
: "${OUT:=$ROOT/out/ginna-powerkey}"
: "${SYSROOT:=$ROOT/out/rootfs}"
clang --target=aarch64-linux-gnu --sysroot="$SYSROOT" -fuse-ld=lld -static -O2 -Wall -Wextra \
	-o "$OUT" "$(dirname "$0")/ginna-powerkey.c"
