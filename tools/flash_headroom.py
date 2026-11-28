#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Reports how much of each environment's app slot its firmware uses.

A build that passes says nothing about how close it came to the slot's end;
this prints it, tightest first, so a board nearing its ceiling shows up in CI
rather than in a failed release. Ported from camillia-mt.

Reads the firmware.bin PlatformIO built and the partition table the
environment builds against, so it measures what ships.

    python3 tools/flash_headroom.py                       # every built env
    python3 tools/flash_headroom.py --min-free 1048576 m9 tab5

With environment names, each one must have been built (a missing image is an
error, so a board can't drop out of the check unnoticed); without, every
firmware environment that has an image is reported.
"""

import argparse
import configparser
import csv
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def app_slot_bytes(partitions_csv: str) -> int:
    """Size of the smallest app partition: an OTA image must fit either slot."""
    smallest = None
    with open(partitions_csv, newline="", encoding="utf-8") as fh:
        for row in csv.reader(fh):
            cells = [c.strip() for c in row]
            if len(cells) < 5 or cells[0].startswith("#") or cells[1] != "app":
                continue
            size = int(cells[4], 0)
            smallest = size if smallest is None else min(smallest, size)
    if smallest is None:
        raise ValueError(f"no app partition in {partitions_csv}")
    return smallest


def setting(ini: configparser.ConfigParser, section: str, key: str):
    """A key of an env section, following extends= and then [env]."""
    seen = set()
    hop = section
    while hop and hop not in seen and ini.has_section(hop):
        seen.add(hop)
        if ini.has_option(hop, key):
            return ini.get(hop, key)
        hop = ini.get(hop, "extends", fallback="").strip() or None
    return ini.get("env", key, fallback=None) if ini.has_section("env") else None


def firmware_envs(ini: configparser.ConfigParser):
    """Every [env:x] with a partition table: the host test envs have none."""
    for section in ini.sections():
        if section.startswith("env:") and setting(ini, section, "board_build.partitions"):
            yield section[4:]


def headroom(root: str, envs):
    """(rows, missing): rows are (env, used, slot, free), tightest first."""
    ini = configparser.ConfigParser(inline_comment_prefixes=(";",), interpolation=None)
    ini.read(os.path.join(root, "platformio.ini"))
    known = list(firmware_envs(ini))
    wanted = envs or known
    rows, missing = [], []
    for env in wanted:
        if env not in known:
            raise ValueError(f"{env} is not a firmware environment in platformio.ini")
        binary = os.path.join(root, ".pio", "build", env, "firmware.bin")
        if not os.path.isfile(binary):
            missing.append(env)
            continue
        table = setting(ini, "env:" + env, "board_build.partitions")
        slot = app_slot_bytes(os.path.join(root, table))
        used = os.path.getsize(binary)
        rows.append((env, used, slot, slot - used))
    rows.sort(key=lambda r: r[3])
    return rows, missing


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--min-free", type=int, default=0,
                    help="fail if any environment has fewer free bytes than this")
    ap.add_argument("envs", nargs="*", help="environments that must have been built")
    args = ap.parse_args()

    try:
        rows, missing = headroom(ROOT, args.envs)
    except ValueError as e:
        print(f"Error: {e}", file=sys.stderr)
        return 1
    if args.envs and missing:
        print(f"No firmware.bin for: {', '.join(missing)}", file=sys.stderr)
        return 1
    if not rows:
        print("No built environments under .pio/build.")
        return 0

    print(f"{'environment':<16} {'used':>10} {'slot':>10} {'free':>10}    pct")
    low = []
    for env, used, slot, free in rows:
        flag = ""
        if free < args.min_free:
            flag = "  <-- below the floor"
            low.append(env)
        print(f"{env:<16} {used:>10} {slot:>10} {free:>10}  {100.0 * used / slot:5.1f}%{flag}")
    if low:
        print(f"\nUnder {args.min_free} bytes free: {', '.join(low)}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
