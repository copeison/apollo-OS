#!/bin/sh
# Build out/boot-msd.img: the normal ginna kernel + an initramfs whose /init exports the whole eMMC
# over USB mass storage (installer/msd-init.c). Boot it with `fastboot boot out/boot-msd.img`.
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
clang --target=aarch64-linux-gnu -O2 -ffreestanding -fno-stack-protector -nostdlib -static \
	-fuse-ld=lld -Wl,-e,_start -o out/msd-init installer/msd-init.c
cc -O2 -o out/gen_init_cpio kernel/scripts/gen_init_cpio.c   # was usr/ before 7.4
out/gen_init_cpio installer/initramfs.list | gzip -9 > out/initramfs-msd.cpio.gz
RAMDISK="$ROOT/out/initramfs-msd.cpio.gz" OUTNAME=boot-msd.img \
	CMDLINE="console=tty0 rdinit=/init loglevel=4 clk_ignore_unused pd_ignore_unused deferred_probe_timeout=30" \
	tools/mkboot.sh
