# ginna: Arch Linux ARM, Windows Phone themed (direct LK boot)

Moto E 2020 (XT2052-1, SDM632, 2 GB). Old W10M/UEFI project: ../wp10eold (NOTES.md there has the
hardware findings: memory map, panel, touch protocol, eMMC/GPT rules, pstore debugging).

## Rules
- Never write eMMC LBA 0-127 (Motorola HAB-signed GPT, rebuilt every boot) or firmware/EFS partitions.
- The user runs all sudo/flash commands. Test with `fastboot boot` before flashing anything.

## Layout
- kernel/  msm8953-mainline 6.19, branch ginna-arch (dts sdm632-motorola-ginna.dts, config ginna_arch.config)
- tools/mkboot.sh  out/boot.img: header v1, Image.gz + appended DTB (msm-id 349, board-id 8 3), base
  0x80000000, 1-byte dummy ramdisk; cmdline root=/dev/mmcblk0p61 (userdata) rootfstype=ext4
- out/modules  modules_install staging (6.19.0-ginna+)

## Build
    cd kernel && make O=../out/kernel ARCH=arm64 LLVM=1 defconfig ginna_arch.config
    make -j$(nproc) O=../out/kernel ARCH=arm64 LLVM=1 Image.gz qcom/sdm632-motorola-ginna.dtb modules
    make O=../out/kernel ARCH=arm64 LLVM=1 INSTALL_MOD_PATH=$PWD/../out/modules INSTALL_MOD_STRIP=1 modules_install
    ../tools/mkboot.sh

## Log
- 2026-12-22: project started. Kernel 28.9 MB uncompressed (defconfig minus other SoC platforms),
  below the stock 39.6 MB, because LK relocates the DTB/ramdisk for arm64 kernels with unknown headroom.
  Framebuffer = LK continuous splash 0x90001000 r8g8b8 (same as upstream sdm632-motorola-ocean).
