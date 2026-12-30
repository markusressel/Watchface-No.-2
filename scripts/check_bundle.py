#!/usr/bin/env python3
"""
Checks the .pbw file of a release build ('just release'): whether it is complete, really a release build, and within the
size limits below. Prints the sizes as a table, on GitHub also as job summary.
"""
import glob
import json
import os
import re
import struct
import sys
import zipfile

from utils import print_color

# Memory that code and global variables take on the watch. Basalt, diorite and flint have 64 KB per app, and the rest is
# the heap for the layers and the weather data. Raise the limit on purpose, in the PR that needs it.
MAX_STATIC_RAM_BYTES = 30 * 1024
# Gabbro has 128 KB, and the code of the rings in addition
MAX_STATIC_RAM_BYTES_OF_PLATFORM = {"gabbro": 36 * 1024}

MAX_JS_BYTES = 420 * 1000

# Offset of virtual_size in the header of pebble-app.bin (PebbleProcessInfo in the SDK)
VIRTUAL_SIZE_OFFSET = 128

PLATFORM_FILES = ["pebble-app.bin", "app_resources.pbpack", "manifest.json"]

# In a comment of the files that scripts/generate.py creates, so minified code doesn't contain it
COMMENT_MARKER = b"AUTO-GENERATED FILE"

# What the source code uses, and the permission that the Pebble app wants to see declared for it
PERMISSION_PATTERNS = [
    ("Location", "src/js-modern/**/*.js", r"navigator\.geolocation"),
    ("Health", "src/c/**/*.c", r"\bhealth_service_\w+"),
]


def find_in_sources(pattern, regex):
    """Returns all matches in the files, without generated ones."""
    matches = set()
    for path in glob.glob(pattern, recursive=True):
        if "generated" in path.split(os.sep):
            continue
        with open(path) as f:
            matches.update(re.findall(regex, f.read()))
    return matches


def check_permissions(app_info):
    """
    The phone blocks everything that isn't declared in pebble.usesPermissions of package.json, which no other test
    notices: the emulator only logs a warning.
    """
    if app_info.get("manifestVersion") != 2:
        return ["appinfo.json doesn't have manifestVersion 2, update the Pebble SDK to 4.44 or later"]

    permissions = app_info.get("usesPermissions") or []
    names = {permission["name"] for permission in permissions}
    domains = {
        domain for permission in permissions if permission["name"] == "Internet"
        for domain in permission["parameters"]["domains"]
    }

    problems = []
    for host in sorted(find_in_sources("src/js-modern/**/*.js", r"[\"'`]https?://([\w.-]+)")):
        if not any(host == domain or host.endswith("." + domain) for domain in domains):
            problems.append(f"The Internet permission for {host} is not declared in package.json")
    for name, pattern, regex in PERMISSION_PATTERNS:
        if name not in names and find_in_sources(pattern, regex):
            problems.append(f"The {name} permission is not declared in package.json")
    return problems


def check_bundle(path):
    """Returns the problems and the rows of the size table."""
    with open("package.json") as f:
        package = json.load(f)
    platforms = package["pebble"]["targetPlatforms"]

    problems = []
    rows = [("File", "Size", "Limit")]
    with zipfile.ZipFile(path) as bundle:
        content = {name: bundle.read(name) for name in bundle.namelist()}

    expected = {"appinfo.json", "pebble-js-app.js"} | {f"{p}/{file}" for p in platforms for file in PLATFORM_FILES}
    for name in sorted(expected - set(content)):
        problems.append(f"{name} is missing")
    bundled_platforms = {name.split("/")[0] for name in content if "/" in name}
    for name in sorted(bundled_platforms - set(platforms)):
        problems.append(f"{name} is not in pebble.targetPlatforms of package.json")

    for platform in platforms:
        binary = content.get(f"{platform}/pebble-app.bin")
        if binary is None:
            continue
        if not binary.startswith(b"PBLAPP"):
            problems.append(f"{platform}/pebble-app.bin is not a Pebble app")
            continue
        ram = struct.unpack_from("<H", binary, VIRTUAL_SIZE_OFFSET)[0]
        rows.append((f"{platform}: code and variables in RAM", ram, MAX_STATIC_RAM_BYTES_OF_PLATFORM.get(platform, MAX_STATIC_RAM_BYTES)))
        if b"-debug-" in binary:
            problems.append(f"{platform}/pebble-app.bin is a debug build")

    script = content.get("pebble-js-app.js", b"")
    rows.append(("pebble-js-app.js", len(script), MAX_JS_BYTES))
    if COMMENT_MARKER in script:
        problems.append("pebble-js-app.js is not minified")

    app_info = json.loads(content.get("appinfo.json", b"{}"))
    if app_info.get("uuid") != package["pebble"]["uuid"]:
        problems.append("appinfo.json has a different UUID than package.json")
    problems.extend(check_permissions(app_info))

    for name, size, limit in rows[1:]:
        if size > limit:
            problems.append(f"{name}: {size} bytes, the limit is {limit}")
    return problems, rows


def main():
    paths = sys.argv[1:] or glob.glob("build/*.pbw")
    if len(paths) != 1:
        raise SystemExit(f"Expected one .pbw file, found {len(paths)}. Run 'just release' first.")

    problems, rows = check_bundle(paths[0])
    for name, size, limit in rows:
        print(f"{name:<40} {size:>10} {limit:>10}")
    if summary := os.environ.get("GITHUB_STEP_SUMMARY"):
        with open(summary, "a") as f:
            f.write("\n".join(f"| {' | '.join(map(str, row))} |" for row in [rows[0], ("---",) * 3, *rows[1:]]) + "\n")

    for problem in problems:
        print_color(f"ERROR: {problem}", "red")
    if not problems:
        print_color("OK", "green")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
