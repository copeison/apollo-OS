# Patches

Apollo OS runs patched upstream software. Those source trees are too big for
this repository and live beside it, outside git (see `.gitignore`). What is
kept here are our changes, as `git format-patch` files on top of a fixed
upstream release, so anyone can rebuild exactly what the phone runs.

| Folder       | Upstream                     | Base     | Local tree / branch      | Built by |
|--------------|------------------------------|----------|--------------------------|----------|
| `kernel/`    | Linux (torvalds)             | `v7.4`   | `kernel/` `ginna-camera` | `tools/mkboot.sh` |
| `libcamera/` | libcamera (freedesktop)      | `v0.7.2` | `libcamera/` `apollo`    | `rootfs/libcamera/PKGBUILD` |

Each folder has an `upstream.conf` that names the upstream URL, the base tag,
the local tree and its branch.

The kernel patches include work from the msm8953-mainline project (CPU clocks,
CPR, sound) with their authors and sign-offs kept; the ginna ones are ours.

## Get a tree

```sh
tools/apply-patches.sh kernel       # clones v7.4 into kernel/, applies the patches
tools/apply-patches.sh libcamera    # clones v0.7.2 into libcamera/, applies the patches
```

Give a second argument to put the tree somewhere else. Then build the kernel
as in `NOTES.md`, or build libcamera on the phone with `makepkg` in
`rootfs/libcamera/` (it applies the same patches to the release tarball).

## After changing a tree

Commit in the tree (on the branch in `upstream.conf`), then:

```sh
tools/export-patches.sh             # all trees; or: tools/export-patches.sh kernel
```

and commit the changed `patches/` here. The files carry no commit hashes, so
only real changes show up in the diff. When a tree moves to a new branch or
upstream release, update its `upstream.conf` first. For libcamera, add any new
patch file to `source=()` in the PKGBUILD (and a link to it in
`rootfs/libcamera/`).

Nothing private goes into a patch: no firmware, no Motorola blobs, no
EEPROM or calibration dumps. Drivers load such data from the phone at run time.
