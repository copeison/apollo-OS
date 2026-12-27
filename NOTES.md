# ginna: Arch Linux ARM, Windows Phone themed (direct LK boot)

Moto E 2020 (XT2052-1, SDM632, 2 GB). Old W10M/UEFI project: ../wp10eold (NOTES.md there has the
hardware findings: memory map, panel, touch protocol, eMMC/GPT rules, pstore debugging).

## Rules
- Never write eMMC LBA 0-127 (Motorola HAB-signed GPT, rebuilt every boot) or firmware/EFS partitions.
- The user runs all sudo/flash commands. Test with `fastboot boot` before flashing anything.
  `fastboot boot` only tests the kernel: LK boots it with the DTB of the *flashed* boot partition,
  not the one in the sent image (2026-12-24, ginna-2: new kernel ran with the old DT). Device tree
  changes need `fastboot flash boot`; keep the previous image (out/boot.img) to flash back.

## Layout
- kernel/ and libcamera/ are submodules (github copeison/apollo-linux and apollo-libcamera, branch
  apollo in both: the upstream release + our commits). `git submodule update --init` after a clone.
  Work in the submodule on branch apollo, push it, then commit the new submodule commit here (push
  the submodule first, or the main repo points at a commit GitHub doesn't have). For libcamera also
  set _commit in rootfs/libcamera/PKGBUILD.
- kernel/  upstream Linux 7.4 + picked msm8953-mainline patches (cherry-pick -x) + ours, branch
  apollo (was ginna-7.4 → ginna-camera; dts sdm632-motorola-ginna.dts, config ginna_arch.config).
  Old 6.19 branch: ginna-arch.
- libcamera/  libcamera v0.7.2 + ours (S5K3L6/S5K5E9 support, frame length control, auto exposure).
  Patches picked from msm8953-mainline (origin/7.1.3/main): APCS CPU clock driver + bindings, CPR4,
  qcom-cpufreq-nvmem msm8953, icc-clk OPP, PM8953 in qcom-spmi-pmic (2 USIDs, else pmic@1 and its
  regulators never probe), and the msm8953 dts parts (QFPROM, idle states, PSCI domains, APC
  regulator, CPR, APCS, CPU OPP tables).
- tools/mkboot.sh  out/boot.img: header v2, Image.gz + DTB section; kernel at 0x82200000 (above the
  ramdisk 0x81000000, DTB 0x81f00000 and zap 0x81800000; must end below 0x84300000).
- dtbo/  minimal DTBO (flashed to dtbo_a): stock LK otherwise applies Motorola's overlay to our DTB,
  fails, and refuses to boot. Our DTB also carries the stock model, qcom,msm-name and __symbols__.
- Root = dm-0 = super (p60) then userdata (p61), joined by dm-mod.create (by PARTUUID) on the forced
  cmdline; the rootfs image is written to super and grows over both (~28.5 GB).
- installer/  out/boot-msd.img: exports userdata (LUN 0) and super (LUN 1) over USB mass storage
  (stall=0: DWC3 cannot recover from bulk stalls).
- out/modules  modules_install staging (7.4.0-ginna+)

## Build
    cd kernel && make O=../out/kernel ARCH=arm64 LLVM=1 defconfig ginna_arch.config
    make -j$(nproc) O=../out/kernel ARCH=arm64 LLVM=1 Image.gz qcom/sdm632-motorola-ginna.dtb modules
    make O=../out/kernel ARCH=arm64 LLVM=1 INSTALL_MOD_PATH=$PWD/../out/modules INSTALL_MOD_STRIP=1 modules_install
    ../tools/mkboot.sh

## Log
- 2026-12-22: project started. Kernel 28.9 MB uncompressed (defconfig minus other SoC platforms),
  below the stock 39.6 MB, because LK relocates the DTB/ramdisk for arm64 kernels with unknown headroom.
  Framebuffer = LK continuous splash 0x90001000 r8g8b8 (same as upstream sdm632-motorola-ocean).
- 2026-12-23: first direct boot. LK runs our kernel, but:
  - it ignores a DTB appended to Image.gz and boots the boot partition's stock DTB + the Motorola DTBO
    overlay instead (log: "Machine model: ginna", androidboot.dtb_idx=0 dtbo_idx=1);
  - it rewrites console= to console=null.
  Fixes: header v2 boot image with our DTB in the dtb section (offset 0x01f00000, like stock), and
  CONFIG_CMDLINE_FORCE. Debug log via OrangeFox: adb pull /sys/fs/pstore (console-ramoops; our lines
  have no ",cpu" in the timestamp).
- 2026-12-23: minimal DTBO in dtbo_a: LK now boots our DTB. Arch Linux ARM boots, USB NCM network
  (phone 172.16.42.1) + SSH. First boots took minutes: plain mainline has no msm8953 CPU clock /
  cpufreq, so the CPUs stayed at LK's low clock. Moved to Linux 7.4 + the msm8953-mainline CPU
  patches: boot now 16.9 s (11.1 kernel + 5.8 userspace), cpufreq 614-1805 MHz on both clusters,
  CPR speed_bin 6 / fusing rev 2.
  Open: apcs-cci-pll fails to lock (WARN; CCI stays at boot clock); PSCI OSI/PC mode refused by
  firmware so cpuidle domains fail (-95); zap@81800000 reservation fails; "Kernel image misaligned".
- 2026-12-23: touch works on Linux. New driver kernel/drivers/input/touchscreen/chipone_icnl9911.c
  (module; firmware /usr/lib/firmware/chipone/chipone-tianma-ICNL9911C-0288-0000-ginna.bin, from
  wp10eold/blobs, not in git): SRAM upload + CRC at probe, firmware id 9954 version 0288, ~120 Hz
  frames, multitouch. DT: spi_7 with CS as GPIO 136, reset GPIO 64, IRQ GPIO 65 falling.
  CCI clock spam ("apcs-cci-clk-src: RCG did not update") fixed by picking the msm8953-mainline
  alpha-pll fixes (stromer common determine_rate, huayra VCO clamping).
- 2026-12-23: display + GPU on MSM DRM. New panel driver
  kernel/drivers/gpu/drm/panel/panel-motorola-ginna-tianma.c (stock panel node
  mdss_dsi_mot_tianma_620_hd_vid_v0; on/off sequences decoded with tools/dsi-cmds.py), DCS backlight
  /sys/class/backlight/1a94000.dsi.0 (0-4095). msm + panel are modules; simpledrm shows the splash
  until msm takes over. LCDB VSP/VSN via a dummy regulator (LK leaves it on).
  Adreno 506: zap region moved to 0x95000000 (msm8953-mainline 958f00302; 0x81800000 is already
  reserved at boot), firmware /usr/lib/firmware/qcom/{a530_pm4,a530_pfp}.fw and
  qcom/msm8953/motorola/ginna/a506_zap.* (stock blobs, not in git). GPU init OK; no Mesa yet.
  TDDI: the panel reset wipes the touch SRAM, so the touch driver is a DRM panel follower
  (panel = <&panel>) and reloads its firmware after every panel power on.
  Power key works (PM8953 PON): logind default, a short press powers off.
- 2026-12-23: GPU renders. Offline full upgrade (packages resolved on the PC from the phone's local
  db, pacman -Su from a cache dir) + mesa 26.3.3: freedreno FD506, OpenGL ES 3.1 / GL 3.1.
  glmark2-es2-drm at 720x1520: build ~430 fps, texture ~390, phong 330, jellyfish 156,
  desktop blur 89, terrain 19; no GPU faults. alarm is in the video group.
  Power key: rootfs/ginna-powerkey (short press blanks fb0 = panel off, touch reloads on unblank;
  long press powers off via logind).
  Clock: no RTC time and no network time yet; set it before pacman-key (gpg rejects "future"
  keys): date -s @$(date +%s) from the PC.
- 2026-12-23: Wi-Fi works (WCNSS/Pronto + WCN3660B via wcn36xx; firmware "WCN v2.0 RadioPhy
  vIris_TSMC_4.0 with 48MHz XO", NV = stock _epa variant for radio GWLC).
  wcn36xx only takes a MAC from the DT, so wlan0 was 00:00:00:00:00:00 and could not go up:
  rootfs/ginna-wifi-mac (udev) sets the factory MAC from LK's androidboot.wifimacaddr (two
  comma-separated addresses, first = station), still readable in /proc/device-tree/chosen/bootargs.
  With iwd the AP deauthenticated us (reason 7) ~8 s after every handshake, with "wcn36xx: Bad TX
  complete indication" warnings; iwd's ControlPortOverNL80211=false fixed that (EAPOL over a raw
  socket). Switched to NetworkManager + wpa_supplicant (user preference); usb0 stays with networkd.
  NTP sync works over Wi-Fi, so the clock is right once connected.
- 2026-12-24: battery + charging (kernel ginna-battery, 7.4.0-ginna-3+). Under Linux the PMI632 charger
  sat in DISABLE: CHARGING_ENABLE_CMD (0x1042) bit0 was 0, the watchdog off, the chip's limits 4.20 V /
  1.0 A, USB input 500 mA (SDP). drivers/power/supply/qcom_pmi632_{qg,chg}.c: QG gauge (V 0xC0, I 0xC2;
  the burst-average register 0xC6 read 0), OCV tables from the stock ATL profile, battery NTC on the 30K
  pull-up (B3435K table added to qcom-vadc-common), stock-like temperature zones, ICL by APSD result.
  First test on PC USB: +250 mA at 32 C. Under 500 mA input a busy phone can still drain the battery.
  The host's USB link profile has a fixed 172.16.42.2: the phone's DHCP pool had filled with leases for
  the gadget's random host MACs (fixed in mkrootfs: PersistLeases=runtime, pool 100).
- 2026-12-24: cameras (kernel ginna-camera, 7.4.0-ginna-4+). The stock DT doesn't name the sensors
  (mm-camera probes them from userspace); the vendor libmmcamera_<sensor>.so start with a slave-info
  struct (name, 8-bit address, ID register/value), and a throwaway probe module read the IDs: rear
  Samsung S5K3L6 (CCI0 0x2d, ID 0x30c6), front S5K5E9 (CCI1 0x2d, 0x559b), depth OV2180 (CCI1 0x36,
  unused). Their init/mode register tables and timings (line/frame length, pixel clock, lanes,
  settle) come from the same libraries. New drivers s5k3l6.c / s5k5e9.c; CAMSS node added to
  msm8953.dtsi; L22 must be 2.8 V (upstream ginna DT had 1.8 V). CAMSS crashed on the second
  stream-off (ISPIF's reset shared the VFE's power domain link): refcounted. libcamera's simple
  pipeline + software ISP works (rear 1080p 30 fps, front 30 fps) once the dma-buf system heap is
  loaded and readable by the video group (rootfs/camera). No colour tuning yet (green cast).
