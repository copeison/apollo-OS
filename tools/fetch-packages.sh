#!/bin/sh
# tools/fetch-packages.sh ROOT: stage the distro packages in the root tree ROOT (an extracted ALARM
# tarball). Resolves rootfs/packages.txt plus a full upgrade of the base (minus
# rootfs/packages-remove.txt) against ROOT's local pacman database and today's ALARM repositories,
# downloads the packages and signatures into out/pkgcache (kept between builds), and copies them and
# the matching sync databases into ROOT for ginna-firstboot to install offline. Signatures are
# checked by pacman on the phone; nothing downloaded here is executed.
set -e
TOP="$(cd "$(dirname "$0")/.." && pwd)"
R="$(cd "$1" && pwd)"
[ -d "$R/var/lib/pacman/local" ] || { echo "usage: $0 ROOT (with var/lib/pacman/local)" >&2; exit 1; }
: "${MIRROR:=http://mirror.archlinuxarm.org}"
C="$TOP/out/pkgcache"
W="$(mktemp -d)"
trap 'rm -rf "$W"' EXIT
list() { sed -e 's/#.*//' -e '/^[[:space:]]*$/d' "$1"; }

mkdir -p "$C" "$W/db/sync"
ln -s "$R/var/lib/pacman/local" "$W/db/local"
{
	echo "[options]"
	echo "Architecture = aarch64"
	# resolving only: the phone checks package signatures when installing
	echo "SigLevel = Never"
	for repo in core extra alarm aur; do
		echo "[$repo]"
		echo "Server = $MIRROR/\$arch/\$repo"
		printf '%s\n out=%s.db\n' "$MIRROR/aarch64/$repo/$repo.db" "$repo" >> "$W/dbs.txt"
	done
} > "$W/pacman.conf"
aria2c -q -d "$W/db/sync" -i "$W/dbs.txt"

IGN="$(list "$TOP/rootfs/packages-remove.txt" | paste -sd, -)"
pacman --config "$W/pacman.conf" --dbpath "$W/db" -Sup --noconfirm --needed \
	${IGN:+--ignore "$IGN"} $(list "$TOP/rootfs/packages.txt") | grep '^http' > "$W/urls.txt"

: > "$W/dl.txt"
while read -r u; do
	f="${u##*/}"
	[ -s "$C/$f" ] || echo "$u" >> "$W/dl.txt"
	[ -s "$C/$f.sig" ] || echo "$u.sig" >> "$W/dl.txt"
done < "$W/urls.txt"
[ -s "$W/dl.txt" ] && aria2c -q -j8 -x4 -d "$C" -i "$W/dl.txt"

mkdir -p "$R/var/cache/pacman/pkg" "$R/usr/share/ginna"
while read -r u; do
	f="${u##*/}"
	cp "$C/$f" "$C/$f.sig" "$R/var/cache/pacman/pkg/"
done < "$W/urls.txt"
cp "$W"/db/sync/*.db "$R/var/lib/pacman/sync/"
for l in packages.txt packages-remove.txt services.txt locales.txt; do
	install -m644 "$TOP/rootfs/$l" "$R/usr/share/ginna/$l"
done
echo "fetch-packages: $(wc -l < "$W/urls.txt") packages staged ($(du -sh "$R/var/cache/pacman/pkg" | cut -f1))"
