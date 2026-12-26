#!/usr/bin/env python3
import argparse
import os

from utils import run_command


def main():
    """Main function to build the project."""
    parser = argparse.ArgumentParser(description="Build the project. PEBBLE_RELEASE=1 selects a release build.")
    parser.add_argument('--emu', action='store_true', help='Build for emulator.')
    args = parser.parse_args()

    env = os.environ.copy()
    if "PEBBLE_RELEASE" in env:
        print(f"PEBBLE_RELEASE is set to: {env['PEBBLE_RELEASE']}")

    if args.emu or "PEBBLE_EMULATOR_BUILD" in env:
        env["PEBBLE_EMULATOR_BUILD"] = "1"
    else:
        env.pop("PEBBLE_EMULATOR_BUILD", None)

    # pebble-tool 5.3 builds with CMake when a CMakeLists.txt exists. Ours is only there for CLion, the SDK builds
    # with waf (wscript).
    env["PEBBLE_USE_WAF"] = "1"

    # The pebble build command creates the 'build' directory and transpiles the code.
    print("Running pebble build...")
    if run_command("pebble build", env=env, check=False, stream_output=True) != 0:
        print("Pebble build command failed.")
        exit(1)

    print("Build process finished.")

if __name__ == "__main__":
    main()
