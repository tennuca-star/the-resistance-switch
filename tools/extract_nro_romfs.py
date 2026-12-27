#!/usr/bin/env python3
"""Extract the RomFS embedded in a Nintendo Switch homebrew .nro file.

Dependency-free (Python 3 standard library only), so it can run in CI
before/without devkitPro, e.g. to recover `native/romfs/` assets from a
published .nro or to unpack them at build time:

    python3 tools/extract_nro_romfs.py the-resistance-nativo.nro native/romfs
    python3 tools/extract_nro_romfs.py --list the-resistance-nativo.nro

Format notes (libnx / switchbrew):
  * NRO header: magic "NRO0" at 0x10, total NRO size (u32 LE) at 0x18.
    The asset section ("ASET") starts right after the NRO image.
  * ASET header: magic "ASET", version (u32), then icon/NACP/RomFS
    sections, each {offset u64, size u64} relative to the ASET start.
  * RomFS header: 10 x u64 LE -- header size (0x50), then offset/size
    pairs for the directory hash table, directory metadata table, file
    hash table and file metadata table, then the file-data offset.
    All offsets are relative to the start of the RomFS image.
  * Directory metadata entry: parent, sibling, child-dir, child-file and
    hash-next (u32 offsets into the metadata tables, 0xFFFFFFFF = none),
    name length (u32), then the name.  File metadata entry: parent,
    sibling (u32), data offset and size (u64, relative to the file-data
    offset), hash-next and name length (u32), then the name.

Extraction walks the child/sibling linked lists from the root directory,
validates every offset/size against the image bounds, and refuses names
that would escape the output directory.  Existing files are overwritten,
so re-running produces an identical tree.
"""

from __future__ import annotations

import argparse
import struct
import sys
from pathlib import Path

NONE = 0xFFFFFFFF


class NroError(Exception):
    """Raised when the .nro / RomFS image is malformed or unsupported."""


def _check_range(what: str, start: int, size: int, limit: int) -> None:
    if start < 0 or size < 0 or start + size > limit:
        raise NroError(
            f"{what} out of bounds: offset={start} size={size} limit={limit}"
        )


def find_romfs(data: bytes) -> tuple[int, int]:
    """Return (offset, size) of the RomFS image inside an .nro blob."""
    if len(data) < 0x20:
        raise NroError("file too small to be an .nro")
    if data[0x10:0x14] != b"NRO0":
        raise NroError(f"missing NRO0 magic at 0x10 (got {data[0x10:0x14]!r})")
    (nro_size,) = struct.unpack_from("<I", data, 0x18)
    _check_range("NRO image", 0, nro_size, len(data))

    aset = nro_size
    _check_range("ASET header", aset, 8 + 3 * 16, len(data))
    if data[aset : aset + 4] != b"ASET":
        raise NroError(
            f"missing ASET asset header at offset {aset} "
            f"(got {data[aset:aset + 4]!r}); this .nro has no embedded assets"
        )
    # Sections in order: icon, NACP, RomFS. Offsets are ASET-relative.
    sections = struct.unpack_from("<6Q", data, aset + 8)
    romfs_rel, romfs_size = sections[4], sections[5]
    if romfs_size == 0:
        raise NroError("ASET header declares an empty RomFS section")
    _check_range("RomFS section", aset + romfs_rel, romfs_size, len(data))
    return aset + romfs_rel, romfs_size


class RomFs:
    def __init__(self, image: bytes) -> None:
        if len(image) < 0x50:
            raise NroError("RomFS image too small for its header")
        (
            self.header_size,
            self.dir_hash_off,
            self.dir_hash_size,
            self.dir_meta_off,
            self.dir_meta_size,
            self.file_hash_off,
            self.file_hash_size,
            self.file_meta_off,
            self.file_meta_size,
            self.file_data_off,
        ) = struct.unpack_from("<10Q", image, 0)
        if self.header_size != 0x50:
            raise NroError(f"unexpected RomFS header size {self.header_size:#x}")
        self.image = image
        for what, off, size in (
            ("directory hash table", self.dir_hash_off, self.dir_hash_size),
            ("directory metadata table", self.dir_meta_off, self.dir_meta_size),
            ("file hash table", self.file_hash_off, self.file_hash_size),
            ("file metadata table", self.file_meta_off, self.file_meta_size),
            ("file data area", self.file_data_off, 0),
        ):
            _check_range(what, off, size, len(image))

    def _name(self, table_off: int, entry_off: int, header_size: int,
              name_len: int) -> str:
        start = table_off + entry_off + header_size
        _check_range("entry name", start, name_len, len(self.image))
        try:
            name = self.image[start : start + name_len].decode("utf-8")
        except UnicodeDecodeError as exc:
            raise NroError(f"entry name is not valid UTF-8: {exc}") from exc
        if name in (".", "..") or "/" in name or "\\" in name or "\0" in name:
            raise NroError(f"unsafe entry name {name!r}")
        return name

    def dir_entry(self, off: int) -> dict:
        _check_range("directory entry", self.dir_meta_off + off, 24,
                     self.dir_meta_off + self.dir_meta_size)
        parent, sibling, child_dir, child_file, _hash_next, name_len = (
            struct.unpack_from("<6I", self.image, self.dir_meta_off + off)
        )
        return {
            "offset": off,
            "parent": parent,
            "sibling": sibling,
            "child_dir": child_dir,
            "child_file": child_file,
            "name": self._name(self.dir_meta_off, off, 24, name_len),
        }

    def file_entry(self, off: int) -> dict:
        _check_range("file entry", self.file_meta_off + off, 32,
                     self.file_meta_off + self.file_meta_size)
        parent, sibling, data_off, data_size, _hash_next, name_len = (
            struct.unpack_from("<2I2Q2I", self.image, self.file_meta_off + off)
        )
        _check_range("file data", self.file_data_off + data_off, data_size,
                     len(self.image))
        return {
            "offset": off,
            "parent": parent,
            "sibling": sibling,
            "data_off": data_off,
            "data_size": data_size,
            "name": self._name(self.file_meta_off, off, 32, name_len),
        }

    def walk(self):
        """Yield (relative_posix_path, file_entry) for every file, and
        (relative_posix_path, None) for every directory, root excluded."""
        seen_dirs: set[int] = set()
        seen_files: set[int] = set()
        # Stack of (dir_offset, relative_path). Root is entry 0, name "".
        stack: list[tuple[int, str]] = [(0, "")]
        while stack:
            dir_off, rel = stack.pop()
            if dir_off in seen_dirs:
                raise NroError(f"directory metadata cycle at offset {dir_off}")
            seen_dirs.add(dir_off)
            entry = self.dir_entry(dir_off)
            if rel:
                yield rel, None

            # Files in this directory (sibling linked list).
            file_off = entry["child_file"]
            while file_off != NONE:
                if file_off in seen_files:
                    raise NroError(
                        f"file metadata cycle at offset {file_off}")
                seen_files.add(file_off)
                fentry = self.file_entry(file_off)
                if not fentry["name"]:
                    raise NroError(f"file entry {file_off} has an empty name")
                yield (f"{rel}/{fentry['name']}" if rel else fentry["name"],
                       fentry)
                file_off = fentry["sibling"]

            # Subdirectories (sibling linked list), pushed in reverse so
            # traversal order matches the on-disk order.
            subdirs = []
            sub_off = entry["child_dir"]
            while sub_off != NONE:
                sub = self.dir_entry(sub_off)
                if not sub["name"]:
                    raise NroError(
                        f"directory entry {sub_off} has an empty name")
                subdirs.append(
                    (sub_off, f"{rel}/{sub['name']}" if rel else sub["name"]))
                sub_off = sub["sibling"]
            stack.extend(reversed(subdirs))

    def read_file(self, entry: dict) -> bytes:
        start = self.file_data_off + entry["data_off"]
        return self.image[start : start + entry["data_size"]]


def extract(nro_path: Path, out_dir: Path | None) -> list[tuple[str, int]]:
    """Extract (or, with out_dir=None, just list) the RomFS of an .nro.

    Returns a sorted list of (relative_posix_path, size) for all files.
    """
    data = nro_path.read_bytes()
    romfs_off, romfs_size = find_romfs(data)
    romfs = RomFs(data[romfs_off : romfs_off + romfs_size])

    inventory: list[tuple[str, int]] = []
    out_root = out_dir.resolve() if out_dir is not None else None
    for rel, entry in romfs.walk():
        if entry is None:  # directory
            if out_root is not None:
                (out_root / rel).mkdir(parents=True, exist_ok=True)
            continue
        inventory.append((rel, entry["data_size"]))
        if out_root is not None:
            dest = (out_root / rel).resolve()
            if out_root != dest and out_root not in dest.parents:
                raise NroError(f"refusing to write outside output dir: {rel}")
            dest.parent.mkdir(parents=True, exist_ok=True)
            dest.write_bytes(romfs.read_file(entry))
    return sorted(inventory)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Extract the RomFS embedded in a Switch homebrew .nro.")
    parser.add_argument("nro", type=Path, help="path to the .nro file")
    parser.add_argument("output", type=Path, nargs="?",
                        help="output directory (e.g. native/romfs)")
    parser.add_argument("--list", action="store_true",
                        help="only list the RomFS contents, write nothing")
    args = parser.parse_args(argv)
    if not args.list and args.output is None:
        parser.error("output directory is required unless --list is given")

    try:
        inventory = extract(args.nro, None if args.list else args.output)
    except (NroError, OSError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 1

    total = 0
    for rel, size in inventory:
        print(f"{size:>10}  {rel}")
        total += size
    action = "listed" if args.list else f"extracted to {args.output}"
    print(f"{len(inventory)} files, {total} bytes total ({action})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
