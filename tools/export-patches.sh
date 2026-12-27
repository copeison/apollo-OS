#!/bin/bash
# Write the patches of each local tree (kernel/, libcamera/, ...) into
# patches/<name>/ as git format-patch files on top of the upstream base.
#
#   tools/export-patches.sh            all of patches/*/
#   tools/export-patches.sh kernel     just one
#
# The trees themselves are not in this repository (see .gitignore); the
# patches are, so the exact sources the phone runs can be rebuilt from
# upstream with tools/apply-patches.sh.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)

export_one() {
	local dir=$root/patches/$1 url base tree branch
	[[ -f $dir/upstream.conf ]] || { echo "no $dir/upstream.conf" >&2; return 1; }
	# shellcheck disable=SC1091
	source "$dir/upstream.conf"
	local src=$root/$tree
	git -C "$src" rev-parse --verify -q "$base^{commit}" >/dev/null ||
		{ echo "$1: $tree has no $base" >&2; return 1; }
	git -C "$src" rev-parse --verify -q "$branch^{commit}" >/dev/null ||
		{ echo "$1: $tree has no branch $branch" >&2; return 1; }
	if [[ -n $(git -C "$src" status --porcelain --untracked-files=no) ]]; then
		echo "$1: note, $tree has uncommitted changes; only commits are exported" >&2
	fi
	rm -f "$dir"/*.patch
	# --zero-commit and --no-signature: the files only change when the
	# patches do, not every time the branch is rebased
	git -C "$src" format-patch -q --zero-commit --no-signature \
		-o "$dir" "$base..$branch"
	echo "$1: $(ls "$dir"/*.patch 2>/dev/null | wc -l) patches on $base ($branch)"
}

if (($#)); then
	for n in "$@"; do export_one "$n"; done
else
	for d in "$root"/patches/*/; do
		[[ -f $d/upstream.conf ]] && export_one "$(basename "$d")"
	done
fi
