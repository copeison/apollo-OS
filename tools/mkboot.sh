#!/bin/sh
# Build out/boot.img for the stock Motorola LK: Android boot image header v1, Image.gz with the
# ginna DTB appended (LK picks it by qcom,msm-id <349 0> / qcom,board-id <8 3>), 1-byte dummy ramdisk,
# same layout as the edk2 images LK already accepted.
#   tools/mkboot.sh                 kernel already built in out/kernel
#   CMDLINE="..." tools/mkboot.sh   override the command line
#   RAMDISK=file OUTNAME=x.img tools/mkboot.sh   use a real initramfs / another output name
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
K="$ROOT/out/kernel/arch/arm64/boot"
OUT="$ROOT/out"

: "${CMDLINE:=console=tty0 root=/dev/mmcblk0p61 rootfstype=ext4 rootwait rw loglevel=7 clk_ignore_unused pd_ignore_unused deferred_probe_timeout=30}"

cat "$K/Image.gz" "$K/dts/qcom/sdm632-motorola-ginna.dtb" > "$OUT/Image.gz-dtb"
if [ -z "$RAMDISK" ]; then
	RAMDISK="$OUT/ramdisk.dummy"
	printf '\0' > "$RAMDISK"
fi
: "${OUTNAME:=boot.img}"
mkbootimg --header_version 1 \
	--kernel "$OUT/Image.gz-dtb" --ramdisk "$RAMDISK" \
	--base 0x80000000 --kernel_offset 0x00008000 --ramdisk_offset 0x01000000 \
	--tags_offset 0x00000100 --pagesize 2048 \
	--os_version 11.0.0 --os_patch_level 2021-09 \
	--cmdline "$CMDLINE" \
	-o "$OUT/$OUTNAME"
ls -l "$OUT/$OUTNAME"
