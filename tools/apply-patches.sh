#!/bin/bash
# Rebuild a tree from upstream and the patches in patches/<name>/.
#
#   tools/apply-patches.sh kernel [dir]      (dir defaults to the conf's tree)
#
# Clones the upstream base tag (shallow) into dir, then applies the patches
# with git am on a branch named as in upstream.conf. dir must not exist.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
name=${1:?usage: $0 <name> [dir]}
dir=$root/patches/$name
# shellcheck disable=SC1091
source "$dir/upstream.conf"
dest=${2:-$root/$tree}
[[ -e $dest ]] && { echo "$dest exists; give another directory" >&2; exit 1; }

git clone --depth 1 --branch "$base" "$url" "$dest"
git -C "$dest" checkout -q -b "$branch"
git -C "$dest" am -q --keep-cr "$dir"/*.patch
echo "$dest: $branch = $base + $(ls "$dir"/*.patch | wc -l) patches"
