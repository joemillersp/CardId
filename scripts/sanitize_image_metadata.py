#!/usr/bin/env python3
"""Remove image text/EXIF/XMP metadata without decoding or changing pixels.

Usage: python scripts/sanitize_image_metadata.py cards
The same strip_metadata(bytes) function can sanitize historical Git blobs.
"""

from __future__ import annotations

import argparse
from pathlib import Path
import struct


def strip_metadata(data: bytes) -> bytes:
    """Strip PNG textual/EXIF chunks and JPEG EXIF/XMP/IPTC/comment segments."""
    if data.startswith(b"\x89PNG\r\n\x1a\n"):
        output = bytearray(data[:8])
        position = 8
        while position < len(data):
            if position + 12 > len(data):
                raise ValueError("Truncated PNG chunk")
            size, kind = struct.unpack(">I4s", data[position : position + 8])
            end = position + size + 12
            if end > len(data):
                raise ValueError("Truncated PNG payload")
            if kind not in {b"tEXt", b"zTXt", b"iTXt", b"eXIf"}:
                output.extend(data[position:end])
            position = end
            if kind == b"IEND":
                if position != len(data):
                    raise ValueError("Unexpected data after PNG end")
                return bytes(output)
        raise ValueError("PNG has no end chunk")

    if data.startswith(b"\xff\xd8"):
        output = bytearray(data[:2])
        position = 2
        while position < len(data):
            start = position
            if data[position] != 0xFF:
                raise ValueError("Invalid JPEG marker")
            while position < len(data) and data[position] == 0xFF:
                position += 1
            if position >= len(data):
                raise ValueError("Truncated JPEG marker")
            marker = data[position]
            position += 1
            if marker == 0xD9:
                if position != len(data):
                    raise ValueError("Unexpected data after JPEG end")
                output.extend(data[start:position])
                return bytes(output)
            if marker == 0x01 or 0xD0 <= marker <= 0xD7:
                output.extend(data[start:position])
                continue
            if position + 2 > len(data):
                raise ValueError("Truncated JPEG segment")
            size = struct.unpack(">H", data[position : position + 2])[0]
            end = position + size
            if size < 2 or end > len(data):
                raise ValueError("Invalid JPEG segment length")
            if marker not in {0xE1, 0xED, 0xFE}:
                output.extend(data[start:end])
            position = end
            if marker == 0xDA:
                # Scan data contains escaped FF bytes and restart markers.
                # Preserve it verbatim, then resume parsing later segments
                # (progressive JPEGs can contain several scans).
                scan_start = position
                while True:
                    next_marker = data.find(b"\xff", position)
                    if next_marker < 0:
                        raise ValueError("JPEG scan has no end marker")
                    position = next_marker + 1
                    while position < len(data) and data[position] == 0xFF:
                        position += 1
                    if position >= len(data):
                        raise ValueError("Truncated JPEG scan marker")
                    code = data[position]
                    if code == 0 or 0xD0 <= code <= 0xD7:
                        position += 1
                        continue
                    output.extend(data[scan_start:next_marker])
                    position = next_marker
                    break
        raise ValueError("JPEG has no image scan")
    return data


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("paths", type=Path, nargs="+")
    args = parser.parse_args()
    changed = 0
    for supplied in args.paths:
        paths = sorted(supplied.rglob("*")) if supplied.is_dir() else [supplied]
        for path in paths:
            if not path.is_file() or path.suffix.lower() not in {".png", ".jpg", ".jpeg"}:
                continue
            original = path.read_bytes()
            sanitized = strip_metadata(original)
            if sanitized != original:
                path.write_bytes(sanitized)
                changed += 1
    print(f"Removed metadata from {changed} images; compressed pixels preserved.")


if __name__ == "__main__":
    main()
