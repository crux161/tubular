#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Prove planted policy violations fail, without mutating the working tree."""
import json
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


class BoundaryTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        for name in ("LICENSE", "modules", "third_party"):
            source = ROOT / name
            if source.is_dir():
                shutil.copytree(source, self.root / name)
            else:
                shutil.copy(source, self.root / name)

    def run_gate(self, expected=None):
        result = subprocess.run(
            [sys.executable, str(ROOT / "tools/check_boundaries.py"), "--root", str(self.root)],
            capture_output=True, text=True, check=False,
        )
        if expected:
            self.assertNotEqual(result.returncode, 0)
            self.assertIn(expected, result.stderr)
        else:
            self.assertEqual(result.returncode, 0, result.stderr)

    def test_clean(self):
        self.run_gate()

    def test_runtime_violations(self):
        path = self.root / "modules/tubular_core/src/planted.c"
        for violation, diagnostic in (
            ("/* GPL-3.0-only */", "copyleft marker"),
            ("/* GNU General Public License */", "copyleft marker"),
            ('void f(void) { fopen("x", "r"); }', "forbidden runtime dependency"),
            ("#include <fstream>", "forbidden runtime dependency"),
            ("#include <SDL3/SDL.h>", "forbidden runtime dependency"),
            ("void f(void) { getenv(\"X\"); }", "forbidden runtime dependency"),
            ("void f(void) { malloc(10); }", "forbidden runtime dependency"),
            ("void f(void) { sage_alloc(10); }", "forbidden runtime dependency"),
            ("void f(void) { sagelab_open(); }", "forbidden runtime dependency"),
        ):
            with self.subTest(violation=violation):
                path.write_text("/* SPDX-License-Identifier: Apache-2.0 */\n" + violation)
                self.run_gate(diagnostic)

    def test_missing_spdx(self):
        (self.root / "modules/tubular_core/src/planted.c").write_text("int planted;\n")
        self.run_gate("missing Apache-2.0 SPDX")

    def test_public_vendor_include(self):
        (self.root / "modules/tubular_core/include/tubular/planted.h").write_text(
            '/* SPDX-License-Identifier: Apache-2.0 */\n#include "xxhash.h"\n')
        self.run_gate("private or platform include")

    def test_vendor_tampering(self):
        path = self.root / "third_party/xxhash/xxhash.h"
        path.write_text(path.read_text() + "\n/* tampered */\n")
        self.run_gate("SHA-256 differs")

    def test_unlisted_vendor(self):
        (self.root / "third_party/unlisted").mkdir()
        self.run_gate("unlisted vendored dependency")

    def test_unlisted_vendor_file(self):
        (self.root / "third_party/xxhash/unlisted.c").touch()
        self.run_gate("vendored files differ")

    def test_nonpermissive_license(self):
        path = self.root / "third_party/manifest.json"
        manifest = json.loads(path.read_text())
        manifest["dependencies"][0]["license"] = "GPL-3.0-only"
        path.write_text(json.dumps(manifest))
        self.run_gate("permissive allowlist")


if __name__ == "__main__":
    unittest.main()
