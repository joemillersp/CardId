#!/usr/bin/env python3
"""Check tracked content for common publication hazards without printing secrets.

Default: inspect tracked working files. --history inspects every branch/tag and
remote-tracking commit. Use --history --ref HEAD to audit just the branch intended
for publication. This heuristic check is not a guarantee that all secrets or
personal information have been found; review images and Git identities too.
"""

from __future__ import annotations

import argparse
from collections import defaultdict
from pathlib import Path
import re
import subprocess
import sys

from sanitize_image_metadata import strip_metadata


PATTERNS = {
    "personal home path": re.compile(
        rb"(?:[A-Za-z]:[\\/]+Users[\\/]+[^\\/\s\"'<>;]+|"
        rb"/(?:Users|home)/[^/\s\"'<>;]+)"
    ),
    "private key": re.compile(rb"-----BEGIN (?:RSA |EC |OPENSSH |DSA )?PRIVATE KEY-----"),
    "provider token": re.compile(
        rb"(?:gh[pousr]_[A-Za-z0-9]{30,}|github_pat_[A-Za-z0-9_]{30,}|"
        rb"AKIA[0-9A-Z]{16}|sk-(?:proj-)?[A-Za-z0-9_-]{25,}|AIza[0-9A-Za-z_-]{35})"
    ),
    "credential assignment": re.compile(
        rb"(?:api[_-]?key|client[_-]?secret|password|access[_-]?token|connection[_-]?string)"
        rb"\s*[=:]\s*[\"'][^\"'\r\n]{6,}[\"']",
        re.IGNORECASE,
    ),
}
PRIVATE_PATH = re.compile(
    r"(?:^|/)(?:Journal\.docx|captured_screen\.png|path_to_output_image\.jpg|"
    r"occupied_seat\.png|screenshot_[^/]+\.(?:png|jpg)|"
    r"\.env(?:\.[^/]+)?|[^/]+\.(?:pfx|pem|key|user))$|"
    r"(?:^|/)(?:out|build|\.vs|\.vscode|captures|screenshots|private)/|"
    r"\.(?:exe|dll|pdb|obj)$",
    re.IGNORECASE,
)


def git(*args: str) -> bytes:
    return subprocess.check_output(["git", *args], stderr=subprocess.PIPE)


def inspect(path: str, data: bytes) -> set[str]:
    findings = {name for name, pattern in PATTERNS.items() if pattern.search(data)}
    if PRIVATE_PATH.search(path):
        findings.add("private file or generated artifact")
    if path.lower().endswith((".png", ".jpg", ".jpeg")) and data:
        try:
            if strip_metadata(data) != data:
                findings.add("image provenance metadata")
        except ValueError:
            findings.add("malformed image needs review")
    return findings


def scan_history(ref: str | None) -> tuple[dict[str, set[str]], int, int]:
    selector = [ref] if ref else ["--all"]
    commits = git("rev-list", *selector).decode().splitlines()
    objects: dict[bytes, set[str]] = defaultdict(set)
    # Enumerate trees, not just rev-list --objects: identical blobs can have
    # several filenames, including empty private files.
    for commit in commits:
        for record in git("ls-tree", "-rz", commit).split(b"\0"):
            if not record:
                continue
            header, path = record.split(b"\t", 1)
            _, kind, oid = header.split()
            if kind == b"blob":
                objects[oid].add(path.decode("utf-8", errors="replace"))

    findings: dict[str, set[str]] = defaultdict(set)
    with subprocess.Popen(["git", "cat-file", "--batch"], stdin=subprocess.PIPE,
                          stdout=subprocess.PIPE) as batch:
        assert batch.stdin is not None and batch.stdout is not None
        for oid, paths in objects.items():
            batch.stdin.write(oid + b"\n")
            batch.stdin.flush()
            header = batch.stdout.readline().split()
            if len(header) != 3 or header[1] != b"blob":
                raise RuntimeError("Cannot read historical blob")
            size = int(header[2])
            data = batch.stdout.read(size)
            if len(data) != size or batch.stdout.read(1) != b"\n":
                raise RuntimeError("Incomplete historical blob")
            for path in paths:
                for category in inspect(path, data):
                    findings[category].add(path)
        batch.stdin.close()
        if batch.wait() != 0:
            raise RuntimeError("Git object scan failed")
    identities = set(git("log", *selector, "--format=%an <%ae>%n%cn <%ce>").splitlines())
    return findings, len(objects), len(identities)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--history", action="store_true")
    parser.add_argument("--ref", help="History root, e.g. HEAD (default: all refs)")
    args = parser.parse_args()
    if args.ref and not args.history:
        parser.error("--ref requires --history")
    if args.history:
        findings, count, identities = scan_history(args.ref)
        print(f"Scanned {count} historical blobs; {identities} distinct Git identities (values omitted).")
    else:
        root = Path(git("rev-parse", "--show-toplevel").decode().strip())
        findings = defaultdict(set)
        count = 0
        for name in git("ls-files", "-z").decode().split("\0"):
            if name and (root / name).is_file():
                count += 1
                for category in inspect(name, (root / name).read_bytes()):
                    findings[category].add(name)
        print(f"Scanned {count} tracked working files.")
    for category, paths in sorted(findings.items()):
        print(f"{category}:")
        for path in sorted(paths):
            print(f"  {path}")
    if findings:
        print("Review required. Matched values were not printed.")
        return 1
    print("No configured privacy patterns detected.")
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, subprocess.CalledProcessError, RuntimeError) as error:
        print(f"Privacy scan failed: {type(error).__name__}", file=sys.stderr)
        sys.exit(2)
