"""Package the built 3DSX and the project sources, then write SHA-256 hashes."""

from hashlib import sha256
from pathlib import Path
import re
from struct import unpack_from
import subprocess
import sys
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo


ROOT = Path(__file__).resolve().parent.parent
APP = "3ds/poket-reader/poket-reader.3dsx"
PROJECT_FILES = ("VERSION", "Makefile", "README.md", "CHANGELOG.md", "LICENSE",
                 "THIRD_PARTY.md", ".gitignore")
SOURCE_DIRS = ("assets", "docs", "include", "licenses", "scripts", "source", "tests", "vendor")
SOURCE_SUFFIXES = {".awk", ".cpp", ".h", ".hpp", ".md", ".png", ".py", ".rsf", ".sh", ".ttf", ".txt", ".wav"}
THIRD_PARTY = ("assets/fonts/OFL.txt", "vendor/pugixml/LICENSE.md", "licenses/citro2d.txt",
               "licenses/citro3d.txt", "licenses/libctru.txt", "licenses/zlib.txt",
               "licenses/minizip.txt", "licenses/stb_image.txt", "licenses/gcc-GPL-3.0.txt",
               "licenses/gcc-runtime-exception.txt", "licenses/newlib.txt")


def check_binary(binary, version):
    if len(binary) < 44 or binary[:4] != b"3DSX":
        raise ValueError("Expected a built Nintendo 3DS application")
    smdh, smdh_size, romfs = unpack_from("<III", binary, 32)
    if not 44 <= smdh < smdh + smdh_size <= romfs <= len(binary) - 40:
        raise ValueError("Missing or invalid SMDH or RomFS offsets")
    metadata = binary[smdh:smdh + smdh_size]
    if metadata[:4] != b"SMDH" or f"Version {version}".encode("utf-16-le") not in metadata:
        raise ValueError("The application metadata does not contain the requested version")
    if unpack_from("<I", binary, romfs)[0] != 40:
        raise ValueError("Missing RomFS header")
    if "reader-serif.bcfnt".encode("utf-16-le") not in binary[romfs:]:
        raise ValueError("Missing embedded serif font")


def write_zip(path, entries):
    staging = path.with_suffix(".zip.tmp")
    with ZipFile(staging, "w") as archive:
        for name, payload in sorted(entries.items()):
            archive.writestr(ZipInfo(name), payload, compress_type=ZIP_DEFLATED, compresslevel=9)
    with ZipFile(staging) as archive:
        if archive.testzip() is not None or set(archive.namelist()) != set(entries):
            raise ValueError(f"Invalid package: {path.name}")
    staging.replace(path)


def main():
    version = (ROOT / "VERSION").read_text(encoding="utf-8").strip()
    if not re.fullmatch(r"[0-9]+\.[0-9]+\.[0-9]+", version):
        raise ValueError("Invalid application version")
    binary = (ROOT / "poket-reader.3dsx").read_bytes()
    check_binary(binary, version)

    fixture_dir = ROOT / "build" / "release-fixtures"
    subprocess.run([sys.executable, str(ROOT / "tests/fixtures/generate_epubs.py"), str(fixture_dir)],
                   check=True)
    output = ROOT / "build" / "release"
    output.mkdir(parents=True, exist_ok=True)
    stem = f"poket-reader-v{version}"

    installation = output / f"{stem}-3ds.zip"
    bundle = {name: (ROOT / name).read_bytes()
              for name in (*THIRD_PARTY, "LICENSE", "THIRD_PARTY.md", "CHANGELOG.md",
                           "docs/INSTALL.md", "docs/HARDWARE_TESTS.md")}
    bundle[APP] = binary
    bundle["examples/reader.epub"] = (fixture_dir / "reader.epub").read_bytes()
    write_zip(installation, bundle)

    sources = output / f"{stem}-source.zip"
    source_files = [ROOT / name for name in PROJECT_FILES]
    for directory in SOURCE_DIRS:
        source_files.extend(path for path in (ROOT / directory).rglob("*")
                            if path.is_file() and not path.is_symlink()
                            and path.suffix in SOURCE_SUFFIXES)
    write_zip(sources, {f"{stem}/{path.relative_to(ROOT).as_posix()}": path.read_bytes()
                        for path in source_files})

    checksums = output / "SHA256SUMS.txt"
    checksums.write_text("".join(f"{sha256(path.read_bytes()).hexdigest()}  {path.name}\n"
                                 for path in (installation, sources)), encoding="ascii")
    for path in (installation, sources, checksums):
        print(path.relative_to(ROOT))


if __name__ == "__main__":
    main()
