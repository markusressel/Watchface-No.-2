#!/usr/bin/env python3
"""
Static checks of the source code: cppcheck for the C code, and the structure of the C and JavaScript code.

Usage: lint.py [c|architecture]...  (default: all)

Findings that existed when a check was added are listed in scripts/lint-baseline.txt. They are printed, but only new
findings fail. Fix a finding and remove its line there, don't add new lines.
"""
import os
import re
import subprocess
import sys
from collections import Counter, defaultdict

from utils import print_color

BASELINE_FILE = "scripts/lint-baseline.txt"

# --- cppcheck ---

# Style suggestions, printed as a count only
CPPCHECK_REPORT_ONLY = {
    "constParameterCallback", "constParameterPointer", "constVariable", "constVariablePointer", "funcArgNamesDifferent",
    "staticFunction",
}

CPPCHECK_COMMAND = [
    "cppcheck",
    "--enable=warning,style,performance,portability,unusedFunction",
    "--inconclusive",
    "--std=c99",
    "--inline-suppr",
    "--quiet",
    # Messages about the analysis itself instead of the code, and missing newlines at the end of files
    "--suppress=normalCheckLevelMaxBranches",
    "--suppress=simplecppPortabilityNoEofNewline",
    "--template={file}\t{line}\t{id}\t{message}",
    "src/c",
]


def check_c():
    result = subprocess.run(CPPCHECK_COMMAND, capture_output=True, text=True)
    if result.returncode != 0:
        raise SystemExit(f"cppcheck failed:\n{result.stdout}{result.stderr}")

    findings = []
    report_only = Counter()
    for line in result.stderr.splitlines():
        parts = line.split("\t")
        if len(parts) != 4:
            continue
        file, line_number, check, message = parts
        if check in CPPCHECK_REPORT_ONLY:
            report_only[check] += 1
            continue
        # Identify a finding by the first quoted name of the message, because line numbers change all the time
        name = re.search(r"'([^']+)'", message)
        key = f"{check} {file} {name.group(1).replace(' ', '') if name else '-'}"
        findings.append((key, f"{file}:{line_number}: {message} [{check}]"))

    if report_only:
        print("Suggestions that don't fail: " + ", ".join(f"{n}x {check}" for check, n in sorted(report_only.items())))
    return findings


# --- Structure ---

# What the files of a directory must not include or import, and why
LAYER_RULES = [
    ("src/c/settings/", ["src/c/ui/", "src/c/app_messaging/", "src/c/system/", "src/c/main"],
     "settings are the lowest layer"),
    ("src/c/ui/graphics/", ["src/c/ui/layer/", "src/c/settings/", "src/c/app_messaging/", "src/c/system/", "src/c/main"],
     "drawing helpers don't know the widgets or the settings"),
    ("src/c/ui/", ["src/c/main"], "main.c starts the UI, not the other way around"),
    ("src/c/system/", ["src/c/main"], "main.c starts the listeners, not the other way around"),
    ("src/c/app_messaging/", ["src/c/main"], "main.c starts the messaging, not the other way around"),
    ("src/js-modern/generated/", ["src/js-modern/"], "generated code only contains data"),
    ("src/js-modern/config/", ["src/js-modern/weather/"], "the weather uses the settings, not the other way around"),
]

# Files that nothing includes or imports by design
ENTRY_POINTS = {
    "src/js-modern/index.js",
    "src/c/release.h",  # added with -include by wscript
}

# Functions that every file may have its own version of
COMMON_FUNCTION_NAMES = {"main", "update_proc"}


def source_files():
    for root, _, files in os.walk("src"):
        for file in files:
            path = os.path.join(root, file)
            if path.startswith(("src/c/", "src/js-modern/")) and path.endswith((".c", ".h", ".js", ".json")):
                yield path


def find_dependencies(path, files):
    """Returns the project files that the given file includes or imports."""
    with open(path) as f:
        content = f.read()
    if path.startswith("src/c/"):
        names = re.findall(r'^\s*#\s*include\s+"([^"]+)"', content, re.MULTILINE)
    elif path.endswith(".js"):
        names = re.findall(r"""^\s*(?:import|export)\b[^;'"=]*['"](\.[^'"]+)['"]""", content, re.MULTILINE)
        names += re.findall(r"""\b(?:require|import)\(\s*['"](\.[^'"]+)['"]""", content)
    else:
        names = []

    dependencies = set()
    for name in names:
        target = os.path.normpath(os.path.join(os.path.dirname(path), name))
        match = next((c for c in (target, target + ".js", target + ".json", target + "/index.js") if c in files), None)
        if match:
            dependencies.add(match)
        else:
            raise SystemExit(f"{path}: '{name}' doesn't exist. Run 'just generate' if it is a generated file.")
    return dependencies


def find_cycles(graph):
    """Returns the groups of files that depend on each other (strongly connected components)."""
    def reachable(start):
        seen, stack = set(), [start]
        while stack:
            for target in graph[stack.pop()]:
                if target not in seen:
                    seen.add(target)
                    stack.append(target)
        return seen

    reach = {file: reachable(file) for file in graph}
    return {tuple(sorted(b for b in reach[a] if a in reach[b])) for a in graph if a in reach[a]}


def check_architecture():
    files = sorted(source_files())
    graph = {file: find_dependencies(file, set(files)) for file in files}
    findings = []

    for file, dependencies in graph.items():
        for layer, forbidden, reason in LAYER_RULES:
            for dependency in sorted(dependencies):
                if file.startswith(layer) and dependency.startswith(tuple(forbidden)) \
                        and not dependency.startswith(layer):
                    findings.append((f"layer {file} {dependency}", f"{file} must not use {dependency}: {reason}"))

    for cycle in sorted(find_cycles(graph)):
        findings.append((f"cycle {','.join(cycle)}", f"circular dependency between {' and '.join(cycle)}"))

    used = set().union(*graph.values()) | ENTRY_POINTS
    for file in files:
        if file not in used and not file.endswith(".c"):
            findings.append((f"unused-file {file}", f"{file} is never included or imported"))

    definitions = defaultdict(set)
    for file in files:
        if file.endswith(".c"):
            with open(file) as f:
                for name in re.findall(r"^[a-zA-Z][\w \t*]*?\b(\w+)\([^;{}]*\)\s*\{", f.read(), re.MULTILINE):
                    definitions[name].add(file)
    for name, places in sorted(definitions.items()):
        if len(places) > 1 and name not in COMMON_FUNCTION_NAMES:
            findings.append((f"duplicate-function {name}", f"{name}() is implemented in {' and '.join(sorted(places))}"))

    return findings


# --- Baseline ---

CHECKS = {"c": check_c, "architecture": check_architecture}


def read_baseline():
    """Returns the known findings per check."""
    baseline = defaultdict(set)
    with open(BASELINE_FILE) as f:
        for line in f:
            line = line.strip()
            if line and not line.startswith("#"):
                check, key = line.split(" ", 1)
                baseline[check].add(key)
    return baseline


def main():
    names = sys.argv[1:] or list(CHECKS)
    if unknown := set(names) - set(CHECKS):
        raise SystemExit(f"Unknown check: {', '.join(sorted(unknown))}")

    baseline = read_baseline()
    new_count = 0
    for name in names:
        print_color(f"--- {name} ---", "bold")
        findings = CHECKS[name]()
        for key, text in findings:
            if key in baseline[name]:
                print_color(f"known: {text}", "yellow")
            else:
                print_color(f"NEW:   {text}", "red")
                print(f"       ({name} {key})")
                new_count += 1
        for key in sorted(baseline[name] - {key for key, _ in findings}):
            print_color(f"fixed: {name} {key} (remove it from {BASELINE_FILE})", "green")

    if new_count:
        print_color(f"\nFAIL: {new_count} new findings", "red")
        return 1
    print_color("\nOK", "green")
    return 0


if __name__ == "__main__":
    sys.exit(main())
