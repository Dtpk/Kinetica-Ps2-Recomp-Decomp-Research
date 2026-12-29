# Kinetica recomp — source-only fork

This is a source-only fork of [ps2-native-recomp](https://github.com/exoteric33/ps2-native-recomp)
with the Kinetica launch script and small host/GPU additions (including the
quick-menu VSync toggle). **No game data is included in this repository:** no
disc image/ISO, no extracted `SCUS_971.32`, no generated game code, no build
output, and no saves/screenshots/memory captures. Those stay local and are
ignored by `.gitignore`.

## Requirements

Linux x86_64 with `git`, `clang`/`libc++`, `cmake`, `ninja`, `python3`, the SDL2
development files, X11/Wayland headers, and a Vulkan driver. The upstream setup
script checks these and can install missing packages when asked:

```bash
bash scripts/setup.sh --native-only --install-deps
```

(Without `--install-deps`, `setup.sh` only reports what is missing.)

## Build from a fresh clone

1. Put your own legally obtained Kinetica PS2 disc backup in `dvd/`, for
   example `dvd/kinetica.iso`. The image is ignored by git.
2. From the repository root, extract, recompile and build Kinetica:

```bash
bash scripts/setup.sh --native-only
bash scripts/port.sh kinetica dvd/kinetica.iso --native-only
```

`port.sh` creates the local `games/kinetica/` data, the recompiled
`generated/kinetica/` sources, and `build/native-kinetica/ps2run`. None of
those are committed.

## Run

Once built, use the included launcher:

```bash
./run-kinetica.sh
```

It auto-detects a disc image in `dvd/` (`.iso`, `.bin`, or `.chd`), runs
`build/native-kinetica/ps2run` with the extracted boot ELF and game directory,
and opens a window. You can also pass an explicit image or extra runner
options:

```bash
./run-kinetica.sh --disc /path/to/kinetica.iso
```

If you already have a working local build of this fork (`build/native-kinetica`
and `games/kinetica` present), just put your ISO in `dvd/` and run
`./run-kinetica.sh` — no rebuild is needed.

## Kinetica-specific changes in this fork

- `run-kinetica.sh`: portable launcher that finds the disc in `dvd/` (or uses
  a path you pass) and starts the native recomp.
- Quick-menu VSync toggle (`host/`, `runtime/src/gs/gpu/`).
- Genericised controller-combo labels in the key card.

For general documentation about the recompiler, see
[`README.md`](README.md). The decompilation research and oracle verification
notes live in the companion repository:
[Dtpk/Kinetica-Ps2-Recomp-Decomp-Research](https://github.com/Dtpk/Kinetica-Ps2-Recomp-Decomp-Research).
