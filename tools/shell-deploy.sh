#!/bin/sh
# tools/shell-deploy.sh [--run]: copy shell/ to the phone, build it there (native, cmake + ninja,
# 2 jobs: more parallel compilers run the 1.7 GB phone out of memory) and install it
# (/usr/bin/ginna-shell, /usr/share/ginna-shell/qml) with su. --run then restarts
# ginna-shell.service. Needs the dev packages from rootfs/packages-dev.txt on the phone.
set -e
TOP="$(cd "$(dirname "$0")/.." && pwd)"
PHONE="${PHONE:-alarm@172.16.42.1}"
tar -C "$TOP/shell" -cf - CMakeLists.txt src qml | \
	ssh "$PHONE" 'rm -rf ginna-shell-src && mkdir ginna-shell-src && tar -C ginna-shell-src -xf - &&
		cmake -S ginna-shell-src -B ginna-shell-build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo \
			-DCMAKE_INSTALL_PREFIX=/usr >/dev/null && cmake --build ginna-shell-build -j2'
echo "built; installing (root password):"
if [ "$1" = "--run" ]; then
	ssh -t "$PHONE" "su -c 'rm -rf /usr/share/ginna-shell/qml && cmake --install /home/alarm/ginna-shell-build >/dev/null && systemctl restart ginna-shell.service && echo installed, restarted'"
else
	ssh -t "$PHONE" "su -c 'rm -rf /usr/share/ginna-shell/qml && cmake --install /home/alarm/ginna-shell-build >/dev/null && echo installed'"
fi
