#!/usr/bin/env python3
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

from generate import generate_settings_test_header
from utils import print_color

# Every test is compiled and run once per variant, because the watch code differs between platforms.
VARIANTS = {
    "color": [],  # basalt
    "bw": ["-DMOCK_PBL_BW="],  # diorite, flint: PBL_COLOR is undefined
    "emery": ["-DPBL_PLATFORM_EMERY"],  # emery: color, and more rows
}

WARNING_FLAGS = [
    "-Wall", "-Wextra", "-Werror",
    "-Wno-unused-parameter",  # SDK callbacks have a fixed signature
    "-Wno-format",  # uint32_t is "unsigned long" on the watch only. The SDK build checks the formats.
]

# Memory errors, leaks and undefined behavior make a test fail
SANITIZER_FLAGS = ["-g", "-fno-omit-frame-pointer", "-fsanitize=address,undefined", "-fno-sanitize-recover=all"]

# Tests that run without the leak check because of a known leak in the watch code. Don't add new ones: fix the leak.
KNOWN_LEAKS = {
    "debug_layer": "debug_layer_add_border() never frees its layer, the SDK doesn't destroy child layers",
}

# Tests that don't support a variant yet. TODO: remove the entries after #38 is merged, and adapt its tests.
SKIPPED_VARIANTS = {
    ("app_messaging", "emery"),  # expects 5 rows at most
    ("clay_settings", "bw"),  # checks the forecast colors
}

TEST_TIMEOUT_SECONDS = 60


def run_single_test(test_file, build_dir, variant="color", coverage=False):
    filename = os.path.basename(test_file)
    test_name = filename.replace("_test.c", "")
    # gcov derives the names of its files from the name of the executable
    suffix = "_test" if coverage else f"_test_{variant}"
    output_executable = os.path.join(build_dir, f"{test_name}{suffix}")

    # Compile the test file, the Unity runner, and include paths for mocks and Unity headers
    compile_command = [
        "gcc",
        "-Itests/c/pebble",  # For mock pebble.h
        "-Itests/c/unity",  # For official unity.h and unity_internals.h
        f"-I{build_dir}",  # For generated headers
        *VARIANTS[variant],
        *WARNING_FLAGS,
        "tests/c/unity/unity.c",  # The Unity framework implementation
        test_file,  # Your test file (which includes the production .c file)
        "-o", output_executable
    ]

    if coverage:
        compile_command.append("--coverage")
    else:
        compile_command.extend(SANITIZER_FLAGS)

    result = {
        "test_name": f"{test_name} ({variant})",
        "compile_success": False,
        "execution_success": False,
        "stdout": "",
        "stderr": "",
        "error_msg": ""
    }

    # Compile test
    try:
        subprocess.run(compile_command, check=True, capture_output=True, text=True)
        result["compile_success"] = True
    except subprocess.CalledProcessError as e:
        result["stdout"] = e.stdout
        result["stderr"] = e.stderr
        return result

    env = os.environ.copy()
    if test_name in KNOWN_LEAKS:
        env["ASAN_OPTIONS"] = "detect_leaks=0"

    # Run test
    try:
        proc_result = subprocess.run(
            [output_executable], check=True, capture_output=True, text=True, timeout=TEST_TIMEOUT_SECONDS, env=env
        )
        result["stdout"] = proc_result.stdout
        result["execution_success"] = True
    except subprocess.CalledProcessError as e:
        result["stdout"] = e.stdout
        result["stderr"] = e.stderr
    except subprocess.TimeoutExpired:
        result["stderr"] = f"Timed out after {TEST_TIMEOUT_SECONDS} s"

    return result


def run_c_host_tests(coverage=False):
    print("Running C host tests (in parallel)...")
    build_dir = "tests/build"
    os.makedirs(build_dir, exist_ok=True)
    generate_settings_test_header(os.path.join(build_dir, "settings_test_data.h"))

    test_files = []
    for root, _, files in os.walk("tests/c"):
        for file in files:
            if file.endswith("_test.c"):
                test_files.append(os.path.join(root, file))

    # Sort test files to ensure deterministic output order
    test_files.sort()

    total_passed = 0
    total_failed = 0
    total_ignored = 0
    total_errors = 0

    unity_re = re.compile(r'(\d+) Tests (\d+) Failures (\d+) Ignored')

    # Run tests in parallel
    with ThreadPoolExecutor() as executor:
        # map ensures results are returned in the same order as test_files
        runs = [
            (f, v) for f in test_files for v in (["color"] if coverage else VARIANTS)
            if (os.path.basename(f).replace("_test.c", ""), v) not in SKIPPED_VARIANTS
        ]
        results = list(executor.map(lambda run: run_single_test(run[0], build_dir, run[1], coverage), runs))

    # Process results in order
    for result in results:
        print(f"--- {result['test_name']} ---")

        if not result["compile_success"]:
            print_color(f"  Compilation FAILED", "red")
            print(result["stdout"])
            print(result["stderr"])
            total_errors += 1
            continue

        print(result["stdout"].strip())

        if not result["execution_success"]:
            if result["stderr"]:
                print(result["stderr"].strip())
            print_color(f"  Execution FAILED", "red")

        match = unity_re.search(result["stdout"])
        if match:
            num_tests = int(match.group(1))
            num_fail = int(match.group(2))
            num_ignored = int(match.group(3))

            total_failed += num_fail
            total_ignored += num_ignored
            total_passed += (num_tests - num_fail - num_ignored)
            if num_fail == 0 and not result["execution_success"]:
                # The sanitizers report leaks after Unity printed its summary
                total_errors += 1
        else:
            # If no Unity summary found but it failed/crashed
            total_errors += 1

    for name, reason in KNOWN_LEAKS.items():
        print_color(f"\nLeak check disabled for {name}: {reason}", "yellow")

    for name, variant in sorted(SKIPPED_VARIANTS):
        print_color(f"\nSkipped {name} ({variant})", "yellow")

    print_color("\n--- C Test Summary ---", "bold")
    total_tests = total_passed + total_failed + total_ignored

    print("-----------------------")
    print(f"{total_tests} Tests {total_failed} Failures {total_ignored} Ignored")

    if total_failed == 0 and total_errors == 0 and total_passed > 0:
        print_color("OK", "green")
        return 0
    else:
        if total_errors > 0:
            print_color(f"FAIL ({total_errors} crashes or compilation failures)", "red")
        else:
            print_color("FAIL", "red")
        return 1


if __name__ == "__main__":
    coverage_requested = "--coverage" in sys.argv
    sys.exit(run_c_host_tests(coverage=coverage_requested))
