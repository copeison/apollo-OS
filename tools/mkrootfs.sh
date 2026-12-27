#!/bin/sh
# Build out/rootfs.img: Arch Linux ARM aarch64 (dl/alarm tarball, signature-checked) as a 4 GiB ext4
# image for ginna's root (dm-0 = super p60 + userdata p61; the image is written to super), with our kernel's modules and the USB gadget
# (network + serial console). Runs under fakeroot: no sudo needed. The filesystem grows to the whole
# partition on first boot (x-systemd.growfs).
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
TAR="$ROOT/dl/alarm/ArchLinuxARM-aarch64-latest.tar.gz"
R="$ROOT/out/rootfs"
IMG="$ROOT/out/rootfs.img"
KREL="$(cat "$ROOT/out/kernel/include/config/kernel.release")"

[ -d "$ROOT/out/modules/lib/modules/$KREL" ] || { echo "modules for $KREL not installed" >&2; exit 1; }
rm -rf "$R" "$IMG"
mkdir -p "$R"

fakeroot -- sh -e -c '
R="$1"; TAR="$2"; ROOT="$3"; KREL="$4"; IMG="$5"
bsdtar -xpf "$TAR" -C "$R"

# our kernel (the Arch linux-aarch64 package is removed by ginna-firstboot)
cp -a "$ROOT/out/modules/lib/modules/$KREL" "$R/usr/lib/modules/"

# touch firmware (Motorola vendor blob, kept outside git): loaded into the ICNL9911C at every boot
TOUCH_FW="${TOUCH_FW:-$HOME/Documents/wp10eold/blobs/touch/chipone-tianma-ICNL9911C-0288-0000-ginna.bin}"
install -Dm644 "$TOUCH_FW" "$R/usr/lib/firmware/chipone/chipone-tianma-ICNL9911C-0288-0000-ginna.bin"

# Adreno 506: signed zap shader (device specific) and the a530 CP microcode, from the stock firmware
GPU_FW="${GPU_FW:-$HOME/Documents/wp10eold/blobs/firmware}"
for f in a506_zap.mdt a506_zap.b00 a506_zap.b01 a506_zap.b02; do
	install -Dm644 "$GPU_FW/$f" "$R/usr/lib/firmware/qcom/msm8953/motorola/ginna/$f"
done
for f in a530_pm4.fw a530_pfp.fw; do
	install -Dm644 "$GPU_FW/$f" "$R/usr/lib/firmware/qcom/$f"
done

# Wi-Fi: WCNSS (Pronto) firmware and the stock NV calibration; stock uses the _epa NV for ginna
# radio variants WCA/GWLC (androidboot.radio=GWLC here), installed under the name the DT asks for
for f in "$GPU_FW"/wcnss.mdt "$GPU_FW"/wcnss.b??; do
	install -Dm644 "$f" "$R/usr/lib/firmware/qcom/msm8953/motorola/ginna/${f##*/}"
done
WLAN_NV="${WLAN_NV:-$HOME/Documents/wp10eold/backup/extracted/vendor_a/etc/wifi/WCNSS_qcom_wlan_nv_epa.bin}"
install -Dm644 "$WLAN_NV" "$R/usr/lib/firmware/qcom/msm8953/motorola/ginna/WCNSS_qcom_wlan_nv.bin"

# sound: ADSP firmware, and the stock register table of the AW882xx speaker amplifier
for f in "$GPU_FW"/adsp.mdt "$GPU_FW"/adsp.b??; do
	install -Dm644 "$f" "$R/usr/lib/firmware/qcom/msm8953/motorola/ginna/${f##*/}"
done
AMP_CFG="${AMP_CFG:-$HOME/Documents/wp10eold/backup/extracted/vendor_a/firmware/aw882xx_spk_reg.bin}"
install -Dm644 "$AMP_CFG" "$R/usr/lib/firmware/qcom/msm8953/motorola/ginna/aw882xx_spk_reg.bin"

# ALSA UCM profile of the sound card (speaker, earpiece, headphones, mics) for PipeWire
install -Dm644 -t "$R/usr/share/alsa/ucm2/conf.d/motorola-ginna" "$ROOT"/rootfs/alsa-ucm/motorola-ginna/*.conf

# WirePlumber: 16-bit to the sound card (it plays 24-bit as silence)
install -Dm644 -t "$R/etc/wireplumber/wireplumber.conf.d" "$ROOT"/rootfs/wireplumber/*.conf

echo ginna > "$R/etc/hostname"
cat > "$R/etc/fstab" <<EOF
/dev/dm-0  /  ext4  rw,noatime,x-systemd.growfs  0 1
EOF

install -m755 "$ROOT/rootfs/ginna-usb-gadget" "$R/usr/local/bin/ginna-usb-gadget"
cat > "$R/etc/systemd/system/ginna-usb-gadget.service" <<EOF
[Unit]
Description=USB gadget (NCM network + ACM serial console)
DefaultDependencies=no
After=sys-kernel-config.mount
Before=network-pre.target
Wants=network-pre.target

[Service]
Type=oneshot
RemainAfterExit=yes
ExecStart=/usr/local/bin/ginna-usb-gadget

[Install]
WantedBy=sysinit.target
EOF
ln -sf /etc/systemd/system/ginna-usb-gadget.service "$R/etc/systemd/system/sysinit.target.wants/ginna-usb-gadget.service"
mkdir -p "$R/etc/systemd/system/getty.target.wants"
ln -sf /usr/lib/systemd/system/serial-getty@.service "$R/etc/systemd/system/getty.target.wants/serial-getty@ttyGS0.service"
# ttyGS0 only exists once the gadget script has run
mkdir -p "$R/etc/systemd/system/serial-getty@ttyGS0.service.d"
cat > "$R/etc/systemd/system/serial-getty@ttyGS0.service.d/gadget.conf" <<EOF
[Unit]
Wants=ginna-usb-gadget.service
After=ginna-usb-gadget.service
EOF

# power key: short press = screen off/on (until the shell compositor owns it), long press = power off
SYSROOT="$R" OUT="$R/usr/local/bin/ginna-powerkey" "$ROOT/rootfs/ginna-powerkey/build.sh"
install -m644 "$ROOT/rootfs/ginna-powerkey/ginna-powerkey.service" "$R/etc/systemd/system/"
mkdir -p "$R/etc/systemd/system/multi-user.target.wants" "$R/etc/systemd/logind.conf.d"
ln -sf /etc/systemd/system/ginna-powerkey.service "$R/etc/systemd/system/multi-user.target.wants/ginna-powerkey.service"
install -m644 "$ROOT/rootfs/ginna-powerkey/ginna-powerkey.conf" "$R/etc/systemd/logind.conf.d/"
install -Dm644 "$ROOT/rootfs/polkit/50-ginna-power.rules" "$R/etc/polkit-1/rules.d/50-ginna-power.rules"

# Wi-Fi: factory MAC from the LK bootargs onto the wcn36xx interface; NetworkManager config
# (NetworkManager leaves usb0 to systemd-networkd)
install -m755 "$ROOT/rootfs/ginna-wifi-mac/ginna-wifi-mac" "$R/usr/local/bin/"
install -Dm644 "$ROOT/rootfs/ginna-wifi-mac/90-ginna-wifi-mac.rules" "$R/etc/udev/rules.d/90-ginna-wifi-mac.rules"
# Bluetooth: factory address from the LK bootargs onto hci0 (BlueZ comes from packages.txt)
install -m755 "$ROOT/rootfs/ginna-bt-addr/ginna-bt-addr" "$R/usr/local/bin/"
install -m644 "$ROOT/rootfs/ginna-bt-addr/ginna-bt-addr.service" "$R/etc/systemd/system/"
mkdir -p "$R/etc/systemd/system/sys-subsystem-bluetooth-devices-hci0.device.wants"
ln -sf /etc/systemd/system/ginna-bt-addr.service "$R/etc/systemd/system/sys-subsystem-bluetooth-devices-hci0.device.wants/ginna-bt-addr.service"
install -Dm644 "$ROOT/rootfs/networkmanager/10-ginna.conf" "$R/etc/NetworkManager/conf.d/10-ginna.conf"
install -Dm644 "$ROOT/rootfs/networkmanager/50-ginna-network.rules" "$R/etc/polkit-1/rules.d/50-ginna-network.rules"

# Selawik (SIL OFL 1.1, from github.com/microsoft/Selawik release 1.01, dl/selawik): the shell font
install -d "$R/usr/share/fonts/selawik" "$R/usr/share/licenses/selawik"
install -m644 "$ROOT"/dl/selawik/x/*.ttf "$R/usr/share/fonts/selawik/"
install -m644 "$ROOT/dl/selawik/LICENSE.txt" "$R/usr/share/licenses/selawik/"
# the shell service (the apollo-shell binary itself is built on the phone for now: tools/shell-deploy.sh)
install -m644 "$ROOT/rootfs/apollo-shell/apollo-shell.service" "$R/etc/systemd/system/"
install -Dm644 "$ROOT/rootfs/apollo-shell/90-apollo-backlight.rules" "$R/etc/udev/rules.d/90-apollo-backlight.rules"
install -Dm644 "$ROOT/rootfs/apollo-shell/50-apollo-settings.rules" "$R/etc/polkit-1/rules.d/50-apollo-settings.rules"
# cameras: the dma-buf heap libcamera's software ISP allocates from, usable by the video group
install -Dm644 "$ROOT/rootfs/camera/ginna-camera.conf" "$R/etc/modules-load.d/ginna-camera.conf"
install -Dm644 "$ROOT/rootfs/camera/70-ginna-dma-heap.rules" "$R/etc/udev/rules.d/70-ginna-dma-heap.rules"
# memory: zram swap (zram-generator) and earlyoom, so memory pressure kills a process instead of
# freezing the phone
install -Dm644 "$ROOT/rootfs/memory/zram-generator.conf" "$R/etc/systemd/zram-generator.conf"
install -Dm644 "$ROOT/rootfs/memory/99-ginna-zram.conf" "$R/etc/sysctl.d/99-ginna-zram.conf"
install -Dm644 "$ROOT/rootfs/memory/earlyoom" "$R/etc/default/earlyoom"
ln -sf /usr/lib/systemd/system/earlyoom.service "$R/etc/systemd/system/multi-user.target.wants/earlyoom.service"
# the software ISP's tuning for the two sensors
for s in s5k3l6 s5k5e9; do
	install -Dm644 "$ROOT/rootfs/camera/$s.yaml" "$R/usr/share/libcamera/ipa/simple/$s.yaml"
done
# app list: developer tools that come with packages (CMake, Vim, the Qt V4L2 utilities) are hidden
# by entries that override theirs
install -Dm644 -t "$R/usr/local/share/applications" "$ROOT"/rootfs/applications/*.desktop

# distro packages (rootfs/packages.txt): staged here, installed offline by ginna-firstboot
"$ROOT/tools/fetch-packages.sh" "$R"
install -m755 "$ROOT/rootfs/ginna-firstboot/ginna-firstboot" "$R/usr/local/bin/"
install -m644 "$ROOT/rootfs/ginna-firstboot/ginna-firstboot.service" "$R/etc/systemd/system/"
ln -sf /etc/systemd/system/ginna-firstboot.service "$R/etc/systemd/system/multi-user.target.wants/ginna-firstboot.service"
# systemd starts the clock no earlier than this file (no RTC time before NTP): keeps pacman-key
# and package signature checks from failing with a 1970 clock
touch "$R/usr/lib/clock-epoch"

# SSH host keys made here (sshdgenkeys.service then has nothing to do): generating RSA keys on
# the phone at first boot is slow, and sshd waits for it
ssh-keygen -q -A -f "$R"

cat > "$R/etc/systemd/network/usb0.network" <<EOF
[Match]
Name=usb0

[Network]
Address=172.16.42.1/24
DHCPServer=yes

[DHCPServer]
PoolOffset=10
PoolSize=100
# the PC end of the gadget gets a new random MAC every boot: leases kept across boots fill the pool
PersistLeases=runtime
EmitDNS=no
EmitRouter=no
EOF

mke2fs -q -t ext4 -L archroot -d "$R" "$IMG" 4G
' sh "$R" "$TAR" "$ROOT" "$KREL" "$IMG"

e2fsck -fn "$IMG" | tail -2
ls -l "$IMG"
