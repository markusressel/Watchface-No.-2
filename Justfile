# renovate: datasource=pypi depName=actionlint-py
actionlint_version := "1.7.12.25"

setup:
    uv tool install pebble-tool --python 3.13
    pebble sdk install latest

[arg("platform", pattern="phone|basalt|chalk|diorite|emery|flint|gabbro")]
screenshot platform:
    #!/usr/bin/env bash
    if [[ "{{ platform }}" == "phone" ]]; then \
      pebble screenshot --phone 192.168.2.205; \
    else \
      pebble screenshot --emulator "{{ platform }}"; \
    fi

generate:
    ./scripts/generate.py

# Only after changing the fonts of the time or their sizes, the results are committed
generate-time-fonts:
    ./scripts/generate_time_fonts.py

build: generate
    ./scripts/build.py

release: generate
    PEBBLE_RELEASE=1 ./scripts/build.py

clean-emulator platforms: kill wipe

[arg("mode", pattern="debug|release")]
[arg("platforms", pattern="phone|basalt|chalk|diorite|emery|flint|gabbro")]
run mode *platforms:
    ./scripts/run.py {{ platforms }} --{{ mode }}

[arg("platform", pattern="basalt|chalk|diorite|emery|flint|gabbro")]
app-config platform:
    ./scripts/config.py --emulator "{{ platform }}"

kill:
    pebble kill

wipe: kill
    pebble wipe

[arg("mode", pattern="debug|release")]
[arg("platform", pattern="phone|basalt|chalk|diorite|emery|flint|gabbro")]
deploy mode platform:
    ./scripts/run.py {{ platform }} --logs --{{ mode }}

[arg("platform", pattern="phone|basalt|chalk|diorite|emery|flint|gabbro")]
logs platform:
    #!/usr/bin/env bash
    if [[ "{{ platform }}" == "phone" ]]; then \
      pebble logs --phone 192.168.2.205; \
    else \
      pebble logs --emulator "{{ platform }}"; \
    fi

clean:
    pebble clean
    find . -name "*.gcda" -delete
    find . -name "*.gcno" -delete
    find . -name "*.gcov" -delete
    rm -rf build/coverage
    rm -f coverage.html coverage.css

# Everything that CI checks
check: lint test release check-bundle smoke-test

lint: lint-c lint-js lint-architecture lint-workflows

# cppcheck. Known findings are in scripts/lint-baseline.txt.
lint-c:
    ./scripts/lint.py c

lint-js: generate
    ./node_modules/.bin/eslint src/js-modern

# Layers, circular dependencies, unused files and duplicate functions
lint-architecture: generate
    ./scripts/lint.py architecture

lint-workflows:
    uvx --from actionlint-py=={{ actionlint_version }} actionlint

test: test-c test-js

# Clay ships its code as a zip file, which only the Pebble build unpacks
test-js: generate
    [ -e node_modules/@rebble/clay/dist/js/index.js ] || python3 -m zipfile -e node_modules/@rebble/clay/dist.zip node_modules/@rebble/clay/dist
    ./node_modules/.bin/jest tests/js

# All tests for color and black and white watches, for emery and for round ones, with sanitizers
test-c: generate
    ./scripts/tests.py

# Completeness and size of the .pbw file, needs a 'just release' before
check-bundle:
    ./scripts/check_bundle.py

# Start the watchface in the emulators, fails if it crashes
smoke-test *platforms: generate
    ./scripts/build.py --emu
    ./scripts/smoke_test.py {{ platforms }}

coverage:
    ./scripts/coverage.py
