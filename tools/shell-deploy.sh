#!/bin/sh
# tools/shell-deploy.sh [--run]: copy shell/ to the phone, build it there (native, cmake + ninja,
# 2 jobs: more parallel compilers run the 1.7 GB phone out of memory) and install it
# (/usr/bin/apollo-shell, /usr/share/apollo-shell/qml) with su. --run then restarts
# apollo-shell.service. Needs the dev packages from rootfs/packages-dev.txt on the phone.
set -e
TOP="$(cd "$(dirname "$0")/.." && pwd)"
PHONE="${PHONE:-alarm@172.16.42.1}"
tar -C "$TOP/shell" -cf - CMakeLists.txt src qml | \
	ssh "$PHONE" 'rm -rf apollo-shell-src && mkdir apollo-shell-src && tar -C apollo-shell-src -xf - &&
		cmake -S apollo-shell-src -B apollo-shell-build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo \
			-DCMAKE_INSTALL_PREFIX=/usr >/dev/null && cmake --build apollo-shell-build -j2'
echo "built; installing (root password):"
if [ "$1" = "--run" ]; then
	ssh -t "$PHONE" "su -c 'rm -rf /usr/share/apollo-shell/qml && cmake --install /home/alarm/apollo-shell-build >/dev/null && systemctl restart apollo-shell.service && echo installed, restarted'"
else
	ssh -t "$PHONE" "su -c 'rm -rf /usr/share/apollo-shell/qml && cmake --install /home/alarm/apollo-shell-build >/dev/null && echo installed'"
fi
