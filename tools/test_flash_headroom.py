# SPDX-License-Identifier: GPL-3.0-or-later
"""tools/flash_headroom.py: slot sizes, env lookup and the missing-image rule.

  python3 -m unittest discover -s tools -p 'test_*.py'
"""

import os
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import flash_headroom  # noqa: E402

INI = """
[env]
platform = espressif32

[env:big]
board_build.partitions = p16.csv

[env:small]
board_build.partitions = p8.csv

[env:native]
platform = native

[env:native_lv]
extends = env:native
"""

P16 = """# Name, Type, SubType, Offset, Size
otadata, data, ota, 0xe000, 0x2000,
app0, app, ota_0, 0x10000, 0x640000,
app1, app, ota_1, 0x650000, 0x600000,
nvs, data, nvs, 0xc90000, 0x20000,
"""

P8 = "factory, app, factory, 0x10000, 0x7C0000,\n"


class FlashHeadroomTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)
        (self.root / "platformio.ini").write_text(INI)
        (self.root / "p16.csv").write_text(P16)
        (self.root / "p8.csv").write_text(P8)

    def tearDown(self):
        self.tmp.cleanup()

    def build(self, env, size):
        d = self.root / ".pio" / "build" / env
        d.mkdir(parents=True)
        (d / "firmware.bin").write_bytes(b"\0" * size)

    def test_smallest_app_slot(self):
        self.assertEqual(0x600000, flash_headroom.app_slot_bytes(self.root / "p16.csv"))
        self.assertEqual(0x7C0000, flash_headroom.app_slot_bytes(self.root / "p8.csv"))

    def test_rows_tightest_first_and_native_envs_skipped(self):
        self.build("big", 0x500000)
        self.build("small", 0x100000)
        rows, missing = flash_headroom.headroom(str(self.root), [])
        self.assertEqual(["big", "small"], [r[0] for r in rows])
        self.assertEqual(0x100000, rows[0][3])
        self.assertEqual([], missing)

    def test_named_env_without_image_is_missing(self):
        self.build("big", 16)
        rows, missing = flash_headroom.headroom(str(self.root), ["big", "small"])
        self.assertEqual(["big"], [r[0] for r in rows])
        self.assertEqual(["small"], missing)

    def test_unknown_env_is_an_error(self):
        with self.assertRaises(ValueError):
            flash_headroom.headroom(str(self.root), ["native"])


if __name__ == "__main__":
    unittest.main()
