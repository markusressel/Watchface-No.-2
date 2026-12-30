#!/usr/bin/env python3
"""
Starts the watchface in the emulator of every platform and waits until both sides are running: the window on the watch,
and the PebbleKit JS code on the phone. Fails if the app crashes or logs a JavaScript error.

Usage: smoke_test.py [platform]...  (default: all target platforms)
Needs a debug build, because release builds don't log anything ('just smoke-test' creates it). Saves screenshots to build/screenshots.
"""
import glob
import json
import os
import queue
import re
import subprocess
import sys
import threading
import time
from concurrent.futures import ThreadPoolExecutor

from utils import print_color

SCREENSHOT_DIR = "build/screenshots"

# Logged by window.c, index.js and app_messaging.c. The last one needs messages in both directions: the watch requests the
# settings and the phone answers.
EXPECTED_LOGS = ["main_window_load", "PebbleKit JS ready!", "received settings update"]
# Logged by the firmware if an app crashes, and by the phone side for an uncaught exception and for a network request that
# a real phone would block because of a missing permission
FAILURE_LOG = re.compile(r"App fault!|pkjs> \w*Error: |the phone refuses")

TIMEOUT_SECONDS = 90
# Keep watching for crashes for a moment
SETTLE_SECONDS = 5
SCREENSHOT_ATTEMPTS = 3
INSTALL_ATTEMPTS = 3

# Every pebble command rewrites a file with the ports of all emulators when it connects, without any locking. Two at once
# break the file for good. So only one of them connects at a time, the installed apps still run at the same time.
CONNECT_LOCK = threading.Lock()
# Printed by "pebble install" once it is connected
CONNECTED_LOG = "Installing app"

TOOL_STOPPED = "the pebble tool stopped early"


def read_output(process, output, connected):
    """Puts all lines of the process into the queue, and None at the end."""
    for line in process.stdout:
        if CONNECTED_LOG in line:
            connected.set()
        output.put(line.rstrip())
    output.put(None)
    connected.set()


def wait_for_app(output, lines):
    """Returns None if the app started, otherwise the reason why it didn't."""
    missing = set(EXPECTED_LOGS)
    deadline = time.monotonic() + TIMEOUT_SECONDS
    while (remaining := deadline - time.monotonic()) > 0:
        try:
            line = output.get(timeout=remaining)
        except queue.Empty:
            break
        if line is None:
            return TOOL_STOPPED
        lines.append(line)
        if FAILURE_LOG.search(line):
            return f"found an error: {line}"
        if missing:
            missing = {text for text in missing if text not in line}
            if not missing:
                deadline = time.monotonic() + SETTLE_SECONDS
    return f"not in the log after {TIMEOUT_SECONDS} s: {', '.join(sorted(missing))}" if missing else None


def take_screenshot(platform, lines):
    """Returns whether it worked. The pebble tool sometimes crashes when several emulators run, so it gets a few attempts."""
    screenshot = os.path.join(SCREENSHOT_DIR, f"{platform}.png")
    for attempt in range(SCREENSHOT_ATTEMPTS):
        if attempt > 0:
            time.sleep(2)
        try:
            with CONNECT_LOCK:
                subprocess.run(
                    ["pebble", "screenshot", "--no-open", "--emulator", platform, screenshot],
                    check=True, capture_output=True, text=True, timeout=60,
                )
            return True
        except (subprocess.CalledProcessError, subprocess.TimeoutExpired) as e:
            lines.append(f"Screenshot failed (attempt {attempt + 1}): {e} {e.stderr or ''}")
    return False


def install_and_wait(platform, bundle, lines):
    """Returns None if the app started, otherwise the reason why it didn't."""
    output = queue.Queue()
    connected = threading.Event()
    with CONNECT_LOCK:
        process = subprocess.Popen(
            ["pebble", "install", "--emulator", platform, "--logs", bundle],
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace",
            env={**os.environ, "PYTHONUNBUFFERED": "1"},
        )
        threading.Thread(target=read_output, args=(process, output, connected), daemon=True).start()
        connected.wait(TIMEOUT_SECONDS)
    try:
        return wait_for_app(output, lines)
    finally:
        process.terminate()
        process.wait()


def run_platform(platform, bundle):
    """Returns the platform, the problem (None if everything is fine) and the log of the watch."""
    lines = []
    # The pebble tool sometimes crashes when several emulators start at once, because they share a file. Problems of the
    # watchface itself are never retried.
    for attempt in range(1, INSTALL_ATTEMPTS + 1):
        problem = install_and_wait(platform, bundle, lines)
        if problem != TOOL_STOPPED or attempt == INSTALL_ATTEMPTS:
            break
        lines.append(f"Installation failed (attempt {attempt}): {problem}")
        time.sleep(2)

    if not take_screenshot(platform, lines):
        problem = problem or "taking a screenshot failed"
    return platform, problem, lines


def main():
    with open("package.json") as f:
        platforms = sys.argv[1:] or json.load(f)["pebble"]["targetPlatforms"]
    bundles = glob.glob("build/*.pbw")
    if len(bundles) != 1:
        raise SystemExit(f"Expected one .pbw file, found {len(bundles)}. Run 'just smoke-test'.")
    os.makedirs(SCREENSHOT_DIR, exist_ok=True)

    failed = False
    with ThreadPoolExecutor(len(platforms)) as executor:
        for platform, problem, lines in executor.map(lambda p: run_platform(p, bundles[0]), platforms):
            print("\n".join([f"--- {platform} ---", *lines]))
            if problem:
                failed = True
                print_color(f"{platform}: FAILED, {problem}\n", "red")
            else:
                print_color(f"{platform}: OK\n", "green")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
