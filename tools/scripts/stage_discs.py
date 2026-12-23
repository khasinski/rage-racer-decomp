#!/usr/bin/env python3
"""Stage the boot executables from your own disc dumps.

Track 1 images are looked for in, in order:
  1. --track01 FILE (with exactly one --version)
  2. every --search DIR and every entry of $RAGE_DISC_PATH (':'-separated)
  3. disc/<version>/

Only the image whose boot executable has the expected SHA-1 is accepted, so
directory and file names do not matter. Nothing outside the repo is modified.
"""

from __future__ import annotations

import argparse
import hashlib
import os
import struct
import sys
from dataclasses import dataclass
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
RAW_SECTOR = 2352
DATA_OFFSET = 24
DATA_SIZE = 2048


@dataclass(frozen=True)
class Version:
    name: str
    serial: str
    exe_name: str
    sha1: str


VERSIONS = {
    version.name: version
    for version in (
        Version("PAL", "SCES-006.50", "SCES_006.50", "2913e15648eddef40821c5f666460abc04155ee6"),
        Version("USA", "SLUS-004.03", "SLUS_004.03", "2661e8bf18d209c98fd70d33e18ab88b10abd52b"),
        Version("JAP10", "SLPS-006.00 (v1.0)", "SLPS_006.00", "f0ca386e1c7b2c5961b8c2a53cc751a83ae0d406"),
        Version("JAP11", "SLPS-006.00 (v1.1)", "SLPS_006.00", "bfa7a4cf466480133c10845eae632a0c4e122360"),
        Version("DEMO", "Demo One v5", "RAGE/RAGE.EXE", "6e706fd58000734707b2fe793161e5cc1ada7bed"),
    )
}


class DiscImage:
    """Minimal ISO9660 reader for a raw MODE2/2352 track."""

    def __init__(self, path: Path):
        self.path = path

    def read(self, sector: int, size: int) -> bytes:
        chunks = []
        with self.path.open("rb") as image:
            for index in range((size + DATA_SIZE - 1) // DATA_SIZE):
                image.seek((sector + index) * RAW_SECTOR + DATA_OFFSET)
                chunks.append(image.read(DATA_SIZE))
        data = b"".join(chunks)[:size]
        if len(data) != size:
            raise ValueError(f"{self.path}: truncated image")
        return data

    def root(self) -> tuple[int, int]:
        descriptor = self.read(16, DATA_SIZE)
        if descriptor[1:6] != b"CD001":
            raise ValueError(f"{self.path}: not a raw 2352-byte ISO9660 track")
        return struct.unpack_from("<I", descriptor, 158)[0], struct.unpack_from("<I", descriptor, 166)[0]

    def entries(self, sector: int, size: int) -> dict[str, tuple[int, int]]:
        data = self.read(sector, size)
        found: dict[str, tuple[int, int]] = {}
        offset = 0
        while offset < len(data):
            length = data[offset]
            if length == 0:  # records never cross a sector boundary
                offset = (offset // DATA_SIZE + 1) * DATA_SIZE
                continue
            name_length = data[offset + 32]
            name = data[offset + 33 : offset + 33 + name_length].split(b";")[0]
            found[name.decode("ascii", "replace").upper()] = (
                struct.unpack_from("<I", data, offset + 2)[0],
                struct.unpack_from("<I", data, offset + 10)[0],
            )
            offset += length
        return found

    def file(self, path: str) -> bytes | None:
        location = self.root()
        for part in path.upper().split("/"):
            location = self.entries(*location).get(part)
            if location is None:
                return None
        return self.read(*location)


def candidates(roots: list[Path]) -> list[Path]:
    images: list[Path] = []
    for root in roots:
        if root.is_file():
            images.append(root)
        elif root.is_dir():
            images.extend(
                path
                for path in sorted(root.rglob("*.bin"))
                # Audio tracks of a split dump cannot hold the filesystem.
                if "(Track " not in path.name or "(Track 01)" in path.name or "(Track 1)" in path.name
            )
    return images


def find_executable(version: Version, images: list[Path]) -> tuple[Path, bytes] | None:
    for path in images:
        try:
            data = DiscImage(path).file(version.exe_name)
        except (OSError, ValueError):
            continue
        if data is not None and hashlib.sha1(data).hexdigest() == version.sha1:
            return path, data
    return None


def stage(version: Version, images: list[Path]) -> bool:
    match = find_executable(version, images)
    if match is None:
        return False
    image, data = match
    asset_dir = ROOT / "assets" / version.name
    asset_dir.mkdir(parents=True, exist_ok=True)
    (asset_dir / "main.exe").write_bytes(data)
    system_cnf = DiscImage(image).file("SYSTEM.CNF")
    if system_cnf is not None:
        (asset_dir / "SYSTEM.CNF").write_bytes(system_cnf)
    entry, text_address, text_size = (struct.unpack_from("<I", data, at)[0] for at in (0x10, 0x18, 0x1C))
    print(
        f"{version.name}: {version.serial} staged from {image}, SHA-1 {version.sha1}, "
        f"entry=0x{entry:08X}, text=0x{text_address:08X}/0x{text_size:X}"
    )
    return True


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--version", action="append", choices=list(VERSIONS),
                        help="stage only this version (repeatable; default: all)")
    parser.add_argument("--search", action="append", type=Path, default=[], metavar="DIR",
                        help="directory to search recursively for track 1 images (repeatable)")
    parser.add_argument("--track01", type=Path, help="track 1 image of the one selected version")
    args = parser.parse_args()

    names = args.version or list(VERSIONS)
    if args.track01 and len(names) != 1:
        parser.error("--track01 needs exactly one --version")
    shared = [args.track01] if args.track01 else [
        *args.search, *(Path(entry) for entry in os.environ.get("RAGE_DISC_PATH", "").split(":") if entry)
    ]
    missing = []
    for name in names:
        roots = shared if args.track01 else [*shared, ROOT / "disc" / name]
        if not stage(VERSIONS[name], candidates(roots)):
            missing.append(name)
    for name in missing:
        print(f"{name}: no image with the expected executable found", file=sys.stderr)
    # Asking for everything is best effort: few people own every release.
    return 1 if missing and (args.version or len(missing) == len(names)) else 0


if __name__ == "__main__":
    raise SystemExit(main())
