#
# This file is based on the default set of rules to compile a Pebble project.
#
# Edits made:
# - Added PEBBLE_EMULATOR_BUILD environment variable check to allow building with WF_EMULATOR defined, which is used to run custom code in Emulator environments.
# - Added PEBBLE_RELEASE
# - Added dynamic generation of generated_settings.js based on package.json messageKeys
# - Added Babel transpilation step for modern JavaScript
# - Added minification of the JavaScript in release builds
# - Added cppcheck static analysis, its findings fail the build
#

import os
import subprocess
import shutil

from sh import CommandNotFound, ErrorReturnCode

top = '.'
out = 'build'


def options(ctx):
    ctx.load('pebble_sdk')


def configure(ctx):
    ctx.load('pebble_sdk')


def run_cppcheck(ctx):
    try:
        from sh import cppcheck
        print("Running cppcheck...")
        try:
            cppcheck(
                # Everything except for "information", which reports how cppcheck works instead of problems in the
                # code (e.g. missingIncludeSystem, normalCheckLevelMaxBranches or checkersReport). Neither
                # --inconclusive: guesses must not fail the build, and they differ a lot between versions.
                '--enable=warning,style,performance,portability,unusedFunction',
                '--std=c99',
                # The signatures of callbacks are given by the SDK. Unknown ids are ignored by older versions.
                '--suppress=constParameterCallback',
                '--inline-suppr',
                '--quiet',
                '--template=gcc',
                '--error-exitcode=1',
                'src/c',
                _tty_out=False,
                _err_to_out=True
            )
        except ErrorReturnCode as e:
            ctx.fatal(f"\ncppcheck failed:\n" + e.stdout.decode('utf-8'))
    except (ImportError, CommandNotFound):
        ctx.fatal("\ncppcheck command not found. Please install cppcheck.")

def run_lint_js(ctx):
    try:
        from sh import npx
        print("Running eslint...")
        try:
            npx('eslint', 'src/js-modern/', _tty_out=False)
        except ErrorReturnCode as e:
            ctx.fatal("\nESLint linting failed!\n" + e.stdout.decode('utf-8'))
    except (ImportError, CommandNotFound):
        ctx.fatal("\nnpx or eslint command not found.")

def run_babel_transpilation(ctx):
    # Clean the old pkjs directory
    pkjs_dir = os.path.join('build', 'generated', 'pkjs')
    if os.path.exists(pkjs_dir):
        shutil.rmtree(pkjs_dir)

    # Run Babel transpilation
    print("Transpiling modern JavaScript with Babel...")
    npm_bin = shutil.which('npm')
    if npm_bin is None:
        ctx.fatal("npm command not found. Please install Node.js and npm.")
    env = os.environ.copy()
    env.pop('PYTHONHOME', None)
    env.pop('PYTHONPATH', None)
    subprocess.run([npm_bin, "run", "babel"], env=env, check=True)

def run_js_minification(ctx):
    # Has to run before the files are bundled into the .pbw
    print("Minifying JavaScript with terser...")
    terser_bin = os.path.join('node_modules', '.bin', 'terser')
    if not os.path.exists(terser_bin):
        ctx.fatal("terser not found. Please run 'npm install'.")
    env = os.environ.copy()
    env.pop('PYTHONHOME', None)
    env.pop('PYTHONPATH', None)
    for root, _, files in os.walk(os.path.join('build', 'generated', 'pkjs')):
        for filename in files:
            if filename.endswith('.js'):
                path = os.path.join(root, filename)
                subprocess.run([terser_bin, path, '-o', path, '-c', '-m'], env=env, check=True)

def build(ctx):
    release_build = os.environ.get('PEBBLE_RELEASE') == '1'

    env = os.environ.copy()
    env.pop('PYTHONHOME', None)
    env.pop('PYTHONPATH', None)
    subprocess.run(["just", "generate"], env=env, check=True)

    run_cppcheck(ctx)
    run_lint_js(ctx)
    run_babel_transpilation(ctx)
    if release_build:
        run_js_minification(ctx)

    ctx.load('pebble_sdk')

    if release_build:
        print('Building release mode (PEBBLE_RELEASE=1): APP_LOG disabled')
    else:
        print('Building development mode: APP_LOG enabled')

    build_worker = os.path.exists('worker_src')
    binaries = []

    for p in ctx.env.TARGET_PLATFORMS:
        ctx.set_env(ctx.all_envs[p])
        ctx.set_group(ctx.env.PLATFORM_NAME)

        ctx.env.CFLAGS.append('-include')
        ctx.env.CFLAGS.append('src/c/developer_options.h')

        if release_build:
            ctx.env.CFLAGS.append('-DWF_RELEASE=1')
            ctx.env.CFLAGS.append('-include')
            ctx.env.CFLAGS.append('src/c/release.h')
        else:
            ctx.env.CFLAGS.append('-DWF_DEBUG=1')

        # Check for PEBBLE_EMULATOR_BUILD environment variable
        if os.environ.get('PEBBLE_EMULATOR_BUILD') == '1':
            ctx.env.CFLAGS.append('-DWF_EMULATOR')

        app_elf = '{}/pebble-app.elf'.format(ctx.env.BUILD_DIR)
        ctx.pbl_program(source=ctx.path.ant_glob('src/c/**/*.c'), target=app_elf)

        if build_worker:
            worker_elf = '{}/pebble-worker.elf'.format(ctx.env.BUILD_DIR)
            binaries.append({'platform': p, 'app_elf': app_elf, 'worker_elf': worker_elf})
            ctx.pbl_worker(source=ctx.path.ant_glob('worker_src/c/**/*.c'), target=worker_elf)
        else:
            binaries.append({'platform': p, 'app_elf': app_elf})

    ctx.set_group('bundle')

    # Correctly find JS files inside the build directory using bldnode
    pkjs_node = ctx.bldnode.make_node('generated/pkjs')
    js_files = pkjs_node.ant_glob(['**/*.js', '**/*.json'])
    js_entry = 'build/generated/pkjs/index.js'

    ctx.pbl_bundle(binaries=binaries, js=js_files, js_entry_file=js_entry)
