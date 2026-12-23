#!/bin/sh
# Build out/boot.img for the stock Motorola LK: Android boot image header v2 like the stock ones,
# Image.gz + the ginna DTB in the header's dtb section (LK ignores an appended DTB and falls back to
# the boot partition's stock one), 1-byte dummy ramdisk. The kernel command line is forced in the
# kernel config (LK rewrites the header one), so CMDLINE here is informational.
#   tools/mkboot.sh                 kernel already built in out/kernel
#   CMDLINE="..." tools/mkboot.sh   override the command line
#   RAMDISK=file OUTNAME=x.img tools/mkboot.sh   use a real initramfs / another output name
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
K="$ROOT/out/kernel/arch/arm64/boot"
OUT="$ROOT/out"

# Informational only: the kernel uses its built-in CONFIG_CMDLINE (CONFIG_CMDLINE_FORCE),
# because LK rewrites the boot image's cmdline.
: "${CMDLINE:=console=tty0 dm-mod.waitfor=PARTUUID=6ec717c6-33c3-1dba-b181-ceaceb2632e6,PARTUUID=16f216c9-8796-cabd-0329-95a0166e0561 dm-mod.create=\"ginnaroot,,,rw,0 19005440 linear PARTUUID=6ec717c6-33c3-1dba-b181-ceaceb2632e6 0,19005440 40722399 linear PARTUUID=16f216c9-8796-cabd-0329-95a0166e0561 0\" root=/dev/dm-0 rootfstype=ext4 rootwait rw loglevel=7 clk_ignore_unused pd_ignore_unused deferred_probe_timeout=30}"

if [ -z "$RAMDISK" ]; then
	RAMDISK="$OUT/ramdisk.dummy"
	printf '\0' > "$RAMDISK"
fi
: "${OUTNAME:=boot.img}"
mkbootimg --header_version 2 \
	--kernel "$K/Image.gz" --ramdisk "$RAMDISK" \
	--dtb "$K/dts/qcom/sdm632-motorola-ginna.dtb" --dtb_offset 0x01f00000 \
	--base 0x80000000 --kernel_offset 0x02200000 --ramdisk_offset 0x01000000 \
	--tags_offset 0x00000100 --pagesize 2048 \
	--os_version 11.0.0 --os_patch_level 2021-09 \
	--cmdline "$CMDLINE" \
	-o "$OUT/$OUTNAME"
ls -l "$OUT/$OUTNAME"
