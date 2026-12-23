# Rage Racer Decompilation

![functions](https://img.shields.io/endpoint?url=https%3A%2F%2Fraw.githubusercontent.com%2Fkhasinski%2Frage-racer-decomp%2Fmain%2Fdocs%2Fbadges%2Ffunctions.json) ![code](https://img.shields.io/endpoint?url=https%3A%2F%2Fraw.githubusercontent.com%2Fkhasinski%2Frage-racer-decomp%2Fmain%2Fdocs%2Fbadges%2Fcode.json)

A byte-exact source reconstruction of the PAL PlayStation release of
Rage Racer, target `SCES-006.50`, plus byte-exact USA and Japanese regional
builds that reuse the PAL C wherever the compiler output translates directly,
and a byte-exact pre-release Demo build decompiled largely on its own terms.

This repository is source-only. It does not contain disc images, extracted game
assets, CDDA/XA data, Sony PSYQ SDK files, compiler binaries, generated split
output, local post-build rewrite passes, or decompilation scratch work.
Contributors must provide their own legally obtained copy of the game and local
toolchains.

## Targets

| Version | Executable | SHA-1 | Entry PC | Loads at |
|---|---|---|---:|---:|
| PAL | `SCES_006.50` | `2913e15648eddef40821c5f666460abc04155ee6` | `0x800630B4` | `0x80010000` |
| USA | `SLUS_004.03` | `2661e8bf18d209c98fd70d33e18ab88b10abd52b` | `0x80062DC4` | `0x80010000` |
| Japan v1.0 | `SLPS_006.00` | `f0ca386e1c7b2c5961b8c2a53cc751a83ae0d406` | `0x80062910` | `0x80010000` |
| Japan v1.1 | `SLPS_006.00` | `bfa7a4cf466480133c10845eae632a0c4e122360` | `0x800629F8` | `0x80010000` |
| Demo One v5 (27 Feb 1997) | `RAGE.EXE` | `6e706fd58000734707b2fe793161e5cc1ada7bed` | `0x80069EB8` | `0x80018000` |

PAL and USA have a `0x8B000`-byte payload; the two Japanese executables have
`0x8A800` bytes; the pre-release Demo has `0x8A000` bytes and loads `0x8000`
bytes higher than every retail build.

## Progress

**Executable matching is complete for every target above**, each build
byte-identical to its retail SHA-1. The table below is PAL, the primary
target; see `make report progress VERSION=<region>` for another build's own
numbers.

| Scope | Functions | Code bytes | Data bytes |
|---|---:|---:|---:|
| Game code | 706 / 706 (100.00%) | 100.00% | 99.49% |
| PsyQ libraries | 496 / 496 (100.00%) | 100.00% | 95.89% |
| **Whole executable** | **1202 / 1202 (100.00%)** | **100.00%** | **99.26%** |

The table comes from objdiff comparisons against objects reconstructed from
the retail executable. Remaining data percentage is unpaired padding or
unnamed table data, not a difference in the linked image; BSS matching
measures layout only.

Matching does not imply complete C decompilation. The PAL report also exposes
this separate partition of the same units:

| Source form | Units | Code bytes in these units |
|---|---:|---:|
| C units (header intrinsics allowed) | 362 | 385540 |
| C units with inline ASM or compiler constraints | 12 | 18156 |
| Units with retained ASM or raw opcodes | 21 | 19724 |
| Extracted data and BSS layout | 10 | 0 |

`complete` marks a C unit without included assembly or raw opcode arrays
(inline instructions, header intrinsics, register pins and barriers are
permitted). A mixed C/ASM unit counts entirely under retained assembly, so
these are unit counts, not an instruction-level C percentage. See
[reporting policy](docs/ASM_AND_GTE_POLICY.md).

The regional targets have complete source coverage: every translation unit is
either unchanged PAL C, a region-specific C file, or reconstructed GTE/COP2,
MDEC, or startup assembly via `HANDWRITTEN_ASM` (not counted as completed C;
handwritten origin is inferred from instruction idioms, not the macro name).
`make port VERSION=<region>` bootstraps a new region from PAL and rejects any
gap or overlap in the text range. It refuses a release whose data is already
split into C files, which is every one in the tree; the record of the original
ports is kept in `configs/<version>/portable_text.json`.

| Target | Source-covered text | Coverage | Reused PAL C units |
|---|---:|---:|---:|
| USA | 422988 / 422988 bytes | 100% | 346 / 355 |
| Japan v1.0 | 422316 / 422316 bytes | 100% | 343 / 354 |
| Japan v1.1 | 422544 / 422544 bytes | 100% | 345 / 354 |

Differences between the releases are written as `#ifdef VERSION_...` in the
shared file. A region has its own file only where the original link order or
most of the function body differs.

The pre-release Demo predates the retail builds by months, but it is built the
same way: 351 of its 361 C units are the shared PAL files, and the other ten
are its own startup code, title screen, car select and customise screens and
the BIOS stubs PAL does not link.

## Layout

- `configs/<version>/` - splat config, symbols, relocs, and checksum per target.
- `src/main/` - decompiled C translation units for the main executable.
- `include/` - project headers and local PSYQ-compatible declarations.
- `tools/scripts/` - project-specific build and analysis helpers.
- `docs/names.md` - the naming evidence: what each function and global is, and
  why. Source files are named after their subject, not after whichever function
  happens to sit first in them.

Generated directories such as `asm/`, `linkers/`, `build/`, `assets/`, and
`disc/` are intentionally ignored, along with local scratch/proposal work.

## Toolchain

Linking and assembling use standard GNU binutils on `PATH`
(`mipsel-none-elf-as`, `-ld`, `-objcopy`). Compiling matching C uses old
PlayStation GCC variants plus [maspsx](https://github.com/mkst/maspsx) to
translate Psy-Q style assembly to GNU assembler input; the wrapper fetches
public helper tooling into `build/toolchain/` when needed, but this repository
publishes neither compiler binaries nor SDK material.

The compiler is `cc1` from the `gcc-2.6.3-psx` build of
[old-gcc](https://github.com/decompals/old-gcc), expected at
`build/toolchain/bin/cc1-psx-263`. That is a Linux i386 binary: elsewhere the
wrapper runs it through `qemu-i386` or Docker, one process per file. On macOS a
native build placed next to it as `cc1-psx-263-darwin` is preferred and makes a
full build take seconds; `RAGE_CC1_DARWIN=0` disables it.

Expects `assets/<version>/main.exe` locally for `PAL`, `USA`, `JAP10`,
`JAP11`, and `DEMO`.

## Quick Start

```sh
python3 -m venv .venv
.venv/bin/pip install -r requirements.txt

mkdir -p assets/PAL
cp /path/to/your/SCES_006.50 assets/PAL/main.exe

make split VERSION=PAL
make build VERSION=PAL
make check VERSION=PAL
make progress
```

Use `VERSION=USA`, `JAP10`, `JAP11`, or `DEMO` for another target; see
`make help` for every target. Instead of copying the executable by hand,
`make stage` extracts it from raw track 1 images found under `disc/<version>/`
or in the directories listed in `RAGE_DISC_PATH`; images are recognised by the
SHA-1 of the executable inside, not by name.

`make verify-all` splits, builds and checks every version whose executable is
present. Run it before submitting a change: most sources are shared by all of
them.

## License

See [LICENSE.md](LICENSE.md). Game code and data remain the property of their
respective owners; this repository contains only clean-room reimplementation
source.
