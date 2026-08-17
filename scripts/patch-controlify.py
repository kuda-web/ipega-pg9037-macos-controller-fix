#!/usr/bin/env python3
"""Patch a user-supplied Controlify JAR for PG-9037 on macOS arm64."""

from __future__ import annotations

import argparse
import hashlib
import shutil
import struct
import sys
import zipfile
from pathlib import Path


SDL_RESOURCE = "darwin-aarch64/libSDL3.dylib"
MD5_RESOURCE = "darwin-aarch64/libSDL3.dylib.md5"
DB_RESOURCE = "assets/controlify/controllers/gamecontrollerdb-sdl3.txt"
REQUIRED_RESOURCES = {SDL_RESOURCE, MD5_RESOURCE, DB_RESOURCE}
GUID = "0300aac149190000020400001b010000"
MAPPING = (
    f"{GUID},PG-9037,a:b0,b:b1,back:b10,dpdown:h0.4,dpleft:h0.8,"
    "dpright:h0.2,dpup:h0.1,leftshoulder:b6,leftstick:b13,"
    "lefttrigger:a5,leftx:a0,lefty:a1,rightshoulder:b7,rightstick:b14,"
    "righttrigger:a4,rightx:a2,righty:a3,start:b11,x:b3,y:b4,"
    "platform:macOS,"
)


class PatchError(Exception):
    pass


def parse_args() -> argparse.Namespace:
    project_dir = Path(__file__).resolve().parent.parent
    default_sdl = project_dir / "output" / "libSDL3.dylib"
    parser = argparse.ArgumentParser(
        description="Create a patched copy of a compatible Controlify JAR."
    )
    parser.add_argument("jar", type=Path, help="path to the original Controlify JAR")
    parser.add_argument(
        "--sdl",
        type=Path,
        default=default_sdl,
        help=f"patched arm64 SDL dylib (default: {default_sdl})",
    )
    parser.add_argument(
        "--output",
        type=Path,
        help="output JAR (default: INPUT-stem-pg9037-patched.jar)",
    )
    return parser.parse_args()


def md5_hex(data: bytes) -> str:
    return hashlib.md5(data).hexdigest()


def verify_arm64_macho(data: bytes) -> None:
    if len(data) < 8:
        raise PatchError("SDL dylib is too small to be a Mach-O file")

    magic = data[:4]
    arm64_cpu = 0x0100000C

    if magic in (b"\xcf\xfa\xed\xfe", b"\xfe\xed\xfa\xcf"):
        endian = "<" if magic == b"\xcf\xfa\xed\xfe" else ">"
        cpu_type = struct.unpack(f"{endian}I", data[4:8])[0]
        if cpu_type != arm64_cpu:
            raise PatchError("SDL dylib is Mach-O but is not arm64")
        return

    if magic in (b"\xca\xfe\xba\xbe", b"\xbe\xba\xfe\xca"):
        endian = ">" if magic == b"\xca\xfe\xba\xbe" else "<"
        count = struct.unpack(f"{endian}I", data[4:8])[0]
        if count > 64 or len(data) < 8 + count * 20:
            raise PatchError("SDL dylib has an invalid universal Mach-O header")
        for index in range(count):
            offset = 8 + index * 20
            cpu_type = struct.unpack(f"{endian}I", data[offset : offset + 4])[0]
            if cpu_type == arm64_cpu:
                return
        raise PatchError("SDL universal dylib does not contain arm64")

    raise PatchError("SDL input is not a recognized 64-bit Mach-O dylib")


def unique_archive_entries(archive: zipfile.ZipFile) -> dict[str, zipfile.ZipInfo]:
    entries: dict[str, zipfile.ZipInfo] = {}
    duplicates: list[str] = []
    for info in archive.infolist():
        if info.filename in entries:
            duplicates.append(info.filename)
        entries[info.filename] = info
    if duplicates:
        names = ", ".join(sorted(set(duplicates)))
        raise PatchError(f"input JAR contains duplicate archive entries: {names}")
    return entries


def patched_database(data: bytes) -> bytes:
    try:
        text = data.decode("utf-8")
    except UnicodeDecodeError as error:
        raise PatchError("controller database is not valid UTF-8") from error

    newline = "\r\n" if "\r\n" in text else "\n"
    lines = text.splitlines()
    retained = [line for line in lines if not line.startswith(f"{GUID},")]
    retained.append(MAPPING)
    return (newline.join(retained) + newline).encode("utf-8")


def copy_info(info: zipfile.ZipInfo) -> zipfile.ZipInfo:
    copied = zipfile.ZipInfo(info.filename, info.date_time)
    copied.compress_type = info.compress_type
    copied.comment = info.comment
    copied.extra = info.extra
    copied.internal_attr = info.internal_attr
    copied.external_attr = info.external_attr
    copied.create_system = info.create_system
    copied.create_version = info.create_version
    copied.extract_version = info.extract_version
    copied.flag_bits = info.flag_bits
    return copied


def build_output(source: Path, output: Path, sdl_data: bytes) -> None:
    replacement_md5 = md5_hex(sdl_data).encode("ascii")

    with zipfile.ZipFile(source, "r") as source_zip:
        entries = unique_archive_entries(source_zip)
        missing = sorted(REQUIRED_RESOURCES - entries.keys())
        if missing:
            raise PatchError(
                "Controlify JAR does not have the expected resources: "
                + ", ".join(missing)
            )

        original_md5 = source_zip.read(MD5_RESOURCE).strip().decode("ascii", "strict")
        if len(original_md5) != 32 or any(c not in "0123456789abcdefABCDEF" for c in original_md5):
            raise PatchError("embedded SDL MD5 resource is not a plain 32-character MD5")
        if md5_hex(source_zip.read(SDL_RESOURCE)).lower() != original_md5.lower():
            raise PatchError("input JAR's embedded SDL does not match its stored MD5")

        database = patched_database(source_zip.read(DB_RESOURCE))
        replacements = {
            SDL_RESOURCE: sdl_data,
            MD5_RESOURCE: replacement_md5,
            DB_RESOURCE: database,
        }

        with zipfile.ZipFile(output, "w", allowZip64=True) as output_zip:
            output_zip.comment = source_zip.comment
            for info in source_zip.infolist():
                data = replacements.get(info.filename)
                if data is None:
                    data = source_zip.read(info.filename)
                output_zip.writestr(copy_info(info), data)


def verify_output(output: Path, expected_sdl: bytes) -> None:
    with zipfile.ZipFile(output, "r") as archive:
        entries = unique_archive_entries(archive)
        missing = sorted(REQUIRED_RESOURCES - entries.keys())
        if missing:
            raise PatchError("output JAR lost required resources: " + ", ".join(missing))
        bad_member = archive.testzip()
        if bad_member:
            raise PatchError(f"output JAR integrity check failed at {bad_member}")

        embedded_sdl = archive.read(SDL_RESOURCE)
        stored_md5 = archive.read(MD5_RESOURCE).strip().decode("ascii")
        if embedded_sdl != expected_sdl:
            raise PatchError("output JAR does not contain the supplied SDL dylib")
        if stored_md5 != md5_hex(embedded_sdl):
            raise PatchError("output JAR's SDL MD5 does not match the embedded dylib")

        database = archive.read(DB_RESOURCE).decode("utf-8")
        exact_count = sum(line == MAPPING for line in database.splitlines())
        guid_count = sum(line.startswith(f"{GUID},") for line in database.splitlines())
        if exact_count != 1 or guid_count != 1:
            raise PatchError("output mapping database does not contain exactly one PG-9037 mapping")


def main() -> int:
    args = parse_args()
    source = args.jar.expanduser().resolve()
    sdl_path = args.sdl.expanduser().resolve()
    output = (
        args.output.expanduser().resolve()
        if args.output
        else source.with_name(f"{source.stem}-pg9037-patched.jar")
    )
    backup = source.with_name(f"{source.stem}.backup{source.suffix}")

    try:
        if not source.is_file():
            raise PatchError(f"input JAR not found: {source}")
        if not zipfile.is_zipfile(source):
            raise PatchError(f"input is not a valid ZIP/JAR archive: {source}")
        if not sdl_path.is_file():
            raise PatchError(
                f"patched SDL dylib not found: {sdl_path}\n"
                "Run scripts/build-patched-sdl.sh or pass --sdl."
            )
        if output == source or backup == source or output == backup:
            raise PatchError("input, backup and output paths must be different")

        sdl_data = sdl_path.read_bytes()
        verify_arm64_macho(sdl_data)

        if backup.exists():
            if not backup.is_file() or backup.read_bytes() != source.read_bytes():
                raise PatchError(f"backup already exists with different content: {backup}")
        else:
            shutil.copy2(source, backup)

        temporary_output = output.with_name(f".{output.name}.tmp")
        if temporary_output.exists():
            temporary_output.unlink()
        try:
            build_output(source, temporary_output, sdl_data)
            verify_output(temporary_output, sdl_data)
            temporary_output.replace(output)
        finally:
            if temporary_output.exists():
                temporary_output.unlink()

        if source.read_bytes() != backup.read_bytes():
            raise PatchError("source JAR changed unexpectedly")

    except (OSError, UnicodeError, zipfile.BadZipFile, PatchError) as error:
        print(f"Error: {error}", file=sys.stderr)
        return 1

    print(f"Backup: {backup}")
    print(f"Patched Controlify JAR: {output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
