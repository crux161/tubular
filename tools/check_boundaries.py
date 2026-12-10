#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Offline license, provenance, public-header and runtime dependency gate."""
import argparse
import hashlib
import json
import re
import sys
from pathlib import Path

SOURCE_SUFFIXES = {".c", ".h", ".cc", ".cpp", ".cxx", ".hpp", ".m", ".mm"}
LICENSES = {"Apache-2.0", "MIT", "BSD-2-Clause", "BSD-3-Clause", "Zlib", "CC0-1.0"}
COPYLEFT = re.compile(
    r"\b(?:A?GPL|LGPL|MPL)(?:[- ]\d[^\s*]*)?\b|"
    r"GNU\s+(?:(?:Lesser|Affero)\s+)?General\s+Public\s+License|Mozilla\s+Public\s+License",
    re.IGNORECASE,
)
FORBIDDEN = re.compile(
    r"\b(?:fopen|freopen|fopen_s|freopen_s|getenv|system|popen|malloc|calloc|realloc|free)\s*\("
    r"|#\s*include\s*[<\"](?:fstream|iostream|stdio\.h|stdlib\.h|pthread\.h|windows\.h|unistd\.h)[>\"]"
    r"|\b(?:SDL_\w*|sagelab_\w*|mochibu_\w*|ImGui|sage_\w*|Sage\w+)\b"
    r"|#\s*include\s*[<\"][^>\"]*(?:SDL|sage/|editor)[^>\"]*[>\"]"
)


def check(root):
    errors = []

    def fail(path, reason):
        errors.append(f"{path}: {reason}")

    license_file = root / "LICENSE"
    text = license_file.read_text() if license_file.is_file() else ""
    if "Apache License" not in text or "Version 2.0" not in text or COPYLEFT.search(text):
        fail("LICENSE", "expected the Apache-2.0 license")

    for directory in ("modules", "adapters", "samples", "tests", "tools", "cmake"):
        for path in (root / directory).rglob("*"):
            if not path.is_file():
                continue
            relative = path.relative_to(root)
            source = path.suffix in SOURCE_SUFFIXES
            if not (source or path.suffix in {".py", ".cmake"} or path.name == "CMakeLists.txt"):
                continue
            text = path.read_text(encoding="utf-8")
            if "SPDX-License-Identifier: Apache-2.0" not in "\n".join(text.splitlines()[:3]):
                fail(relative, "missing Apache-2.0 SPDX header")
            if directory != "modules" or not source:
                continue
            if COPYLEFT.search(text):
                fail(relative, "copyleft marker in runtime module")
            # Copyleft checks include comments; dependency checks inspect code
            # so API prose can describe allocator/IO contracts freely.
            runtime_text = re.sub(r"/\*.*?\*/|//[^\n]*", "", text, flags=re.DOTALL)
            runtime_text = re.sub(r"->(?:alloc|realloc|free)\s*\(", "->callback(", runtime_text)
            match = FORBIDDEN.search(runtime_text)
            if match:
                fail(relative, f"forbidden runtime dependency: {match.group(0)}")
            if "include" in path.relative_to(root / "modules").parts:
                for include in re.findall(r"#\s*include\s*[<\"]([^>\"]+)[>\"]", text):
                    if include not in {"stddef.h", "stdint.h"} and not include.startswith("tubular/"):
                        fail(relative, f"private or platform include in public header: {include}")

    manifest_path = root / "third_party/manifest.json"
    readme = root / "third_party/README.md"
    if not readme.is_file():
        fail("third_party/README.md", "missing audited dependency table")
    try:
        manifest = json.loads(manifest_path.read_text())
        entries = manifest["dependencies"]
        if not isinstance(entries, list):
            raise ValueError("dependencies must be a list")
    except (OSError, ValueError, KeyError) as error:
        fail("third_party/manifest.json", f"missing/invalid manifest: {error}")
        entries = []
    declared = set()
    for entry in entries:
        try:
            name = entry["directory"]
            if not re.fullmatch(r"[A-Za-z0-9_-]+", name) or name in declared:
                raise ValueError("invalid or duplicate dependency directory")
            declared.add(name)
            if entry["license"] not in LICENSES:
                raise ValueError("license is not on the permissive allowlist")
            if not re.fullmatch(r"[0-9a-f]{40}", entry["commit"]):
                raise ValueError("dependency must pin an exact upstream commit")
            if not entry["upstream"].startswith("https://"):
                raise ValueError("missing upstream provenance")
            if not entry["audit"] or not entry["files"] or "LICENSE" not in entry["files"]:
                raise ValueError("missing audited license or file hashes")
            dependency = root / "third_party" / name
            actual = {str(p.relative_to(dependency)) for p in dependency.rglob("*") if p.is_file()}
            if actual != set(entry["files"]):
                raise ValueError("vendored files differ from audited manifest")
            for filename, expected in entry["files"].items():
                if hashlib.sha256((dependency / filename).read_bytes()).hexdigest() != expected:
                    fail(f"third_party/{name}/{filename}", "SHA-256 differs from audited pin")
            license_text = (dependency / "LICENSE").read_text()
            if COPYLEFT.search(license_text):
                raise ValueError("vendored LICENSE contains a copyleft marker")
            if readme.is_file():
                table = readme.read_text()
                if any(value not in table for value in (name, entry["license"], entry["commit"])):
                    raise ValueError("README does not record dependency, license and commit")
        except (OSError, KeyError, TypeError, ValueError) as error:
            fail("third_party/manifest.json", str(error))
    actual_dirs = {p.name for p in (root / "third_party").iterdir() if p.is_dir()}
    for name in sorted(actual_dirs - declared):
        fail(f"third_party/{name}", "unlisted vendored dependency")
    return errors


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1])
    args = parser.parse_args()
    errors = check(args.root.resolve())
    for error in errors:
        print(f"Boundary gate FAILED: {error}", file=sys.stderr)
    if errors:
        return 1
    print("Boundary gate passed: runtime isolation, SPDX, licenses and vendor pins")
    return 0


if __name__ == "__main__":
    sys.exit(main())
