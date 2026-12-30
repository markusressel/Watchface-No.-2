# Project: Watchface No. 2

A dot-styled, highly configurable watchface for the Pebble ecosystem.

`GEMINI.md` is a symlink to this file.

# Directives

As a senior engineer agent, adhere to these mandates:

- **Reproduction First**: For bug fixes, always create a reproduction test case or script before implementing a fix.
- **Validation**: Every change must be verified using `just test` (or specific `test-c`/`test-js`) and confirmed by a successful build.
- **Surgical Updates**: Minimize changes to the absolute necessary. Adhere to existing patterns.
- **Source of Truth**:
  - `package.json` -> `pebble.messageKeys`: Authority for all AppMessage communication keys.
  - `src/js-config/configPage.js`: Authority for settings UI and default values. The C defaults in
    `clay_reset_to_default_settings()` (`src/c/settings/clay_settings.c`) duplicate them: keep both in sync.
  - `src/c/developer_options.h`: Authority for debug and developer flags.
- **JS Development**: ONLY edit files in `src/js-modern` and `src/js-config`. Everything in `src/js-modern/generated`,
  `src/c/generated` and `build/generated/pkjs` is auto-generated and gitignored.

# Environment Setup

```shell
# Install dependencies
npm install
just setup
```

`just build` needs the Pebble SDK 4.44 or later and `cppcheck` on the `PATH`, `just test-c` needs `gcc`.

# Build & Deploy

Use the [Justfile](./Justfile) for all operations:

```shell
# Standard build (runs generation and transpilation)
just build

# Clean and build
just clean && just build

# Deploy to emulator (e.g., emery) with logs
just deploy debug emery
```

- `just build` generates code, runs cppcheck and ESLint, transpiles with Babel and compiles all target platforms.
  Findings of cppcheck fail the build, unless they are listed in `scripts/lint-baseline.txt`.
- Target platforms are `basalt`, `diorite`, `flint`, `emery` and `gabbro` (`targetPlatforms` in `package.json`). The
  recipes also accept `chalk`, but the app isn't built for it.
- A build can rewrite `package-lock.json` with newer dependency versions. Don't commit that with unrelated changes.

## Build Flags (C Implementation)

The flags are set as compiler options in `wscript`, never with a `#define` in the source:

- **Debug Build**: `WF_DEBUG` (default)
- **Release Build**: `WF_RELEASE` (via `just release`, or the `release` mode of `just run`/`just deploy`). Compiles
  `APP_LOG` out, makes the JS `logger` a no-op and minifies the JavaScript (in `wscript`, before it is bundled).
- **Emulator Build**: `WF_EMULATOR` (set by `just run`/`just deploy` for emulator platforms, not by `just build`).
  Defaults to the dark theme and keeps the backlight on.

# Testing

```shell
# Run all tests
just test

# Language specific
just test-c
just test-js
```

`just check` runs everything that CI checks: lints, tests, a release build, the bundle check and `just smoke-test`, which
starts the watchface in all emulators and waits until the phone has answered the request for the settings.

- **C Tests**: Use Unity framework in `tests/c`. Every `*_test.c` file is found automatically and compiled into its own
  executable. A test `#include`s the production `.c` file, so it can reach `static` functions, and mocks that file's
  dependencies itself. The Pebble API is mocked in `tests/c/pebble/pebble.h`.
- **JS Tests**: Use Jest in `tests/js`.
- Both suites need the generated files: run `just generate` (or `just build`) first in a fresh checkout.

# Settings Architecture

Modifying settings is a multi-step process:

1. **Define Key**: Add entry to `pebble.messageKeys` in `package.json`.
2. **UI & Default**: Add item to `src/js-config/configPage.js`.
3. **Generate Helper**: Run `just generate` (or `just build`) to update 
    * `src/js-modern/generated/settings.js` and
    * `src/js-modern/generated/configPage.js`
4. **C Storage**: Add the field to the `ClaySettings` struct in `src/c/settings/clay_settings.h`, and its default,
   validation and debug log output to `clay_settings.c`. The whole struct is persisted under one key, so
   `persist_keys.h` only changes for data stored outside of it.
5. **Bump `SETTINGS_VERSION`** in `clay_settings.h` whenever the struct layout changes. The watch then discards its
   stored settings and requests them from the phone again.
6. **C Receipt**: Add the key to `SETTING_FIELDS` in `src/c/app_messaging/app_messaging.c`, or to
   `apply_bool_setting()` for a bit field.
7. **Differences between watches**: `"platformDefaultValues": {"emery": 130}` next to `defaultValue` sets a different
   default for some platforms. The C default needs `#if defined(PBL_PLATFORM_EMERY)` then. `"capabilities": ["ROUND"]`
   hides an item on all watches that aren't round.
   Other capabilities like `COLOR` work the same way. The phone keeps the stored values of items that the page of the
   connected watch doesn't have (`storeKeepingOthers()`).
8. **Tests**: Update the stored layout in `clay_settings_test.c`. Add the key to `s_settings_keys` in
   `app_messaging_test.c` with a mock `MESSAGE_KEY_*` definition; a test fails if a key of `configPage.js` is missing.

Settings used only by the phone (e.g. `ClearWeatherCache`) skip steps 4 to 6. Add them to `PHONE_ONLY_SETTINGS` in
`src/js-modern/config/config.js`, so they are not sent to the watch.

**Note**: A `just clean` is required if `package.json` message keys change to ensure they are picked up by the Pebble build system.

# Adding a Widget

1. Add its id to `WidgetId` in `src/c/settings/widget_id.h` and `src/js-modern/config/config.js`. Ids are stored in the
   settings: append new ones, never renumber.
2. Create `src/c/ui/layer/<widget>.{c,h}` with a create, a destroy and an update function. Update all rows showing the
   widget with `ui_state_for_each_layer()`; `clay_layout_contains()` tells whether any row does.
3. Add a row to `WIDGET_TABLE` in `src/c/ui/widget_table.c`.
4. Call the update function where its data changes (e.g. a listener in `src/c/system/`).
5. Add it to the options of all `Row<N>Widget` selects in `src/js-config/configPage.js`.
6. Add a `tests/c/<widget>_test.c`, and mocks of the create and destroy functions to `ui_state_test.c`.

# Fonts of the Time

`TimeFont` selects what the time is drawn with. The layout must not depend on it: `watch_layout.c` sets the height of the
row, and `time_font_find_size()` picks the largest size whose digits fit. Fonts have empty space around their digits, so
`time_font_sizes.h` contains the measured pixels of every size. To add a font or change the sizes:

1. Put the font and its license into `resources/fonts`, and append it to `TimeFont` in `clay_settings.h` and to `FONTS`
   in `scripts/generate_time_fonts.py`. The digits need equal widths, and strokes
   about as thick as the dots (a fifth of the height): thin fonts look out of place.
2. Run `just generate-time-fonts`. It updates `time_font_sizes.h` and the resources in `package.json`: commit both.
   Fonts of the firmware (`FONT_KEY_...`) need no files. Add their measured digits to `SYSTEM_FONTS` instead. They come
   after all other fonts in the enum, so a new font file needs a change of the generator, not of the stored numbers.
3. Add it to the options of `TimeFont` in `configPage.js`, and the last value to `clay_sanitize_settings()`.

# Project Structure

- `src/c/`: Pebble C source code.
  - `app_messaging/`: Communication with JS.
  - `settings/`: Persistence and configuration storage.
  - `system/`: Listeners for battery, health, phone connection and time ticks.
  - `weather/`: Weather data, its persistence and when to request it.
  - `ui/`: Layout and drawing logic. `widget_table.c` describes all widgets.
  - `ui/graphics/`: Pixel matrix (dotted font) and graph drawing.
  - `ui/layer/`: Specific watchface components (time, weather, etc.).
- `resources/fonts/`: Fonts for the time, and their licenses.
- `src/js-config/`: Clay config page definition (`configPage.js`). `scripts/generate.py` parses it as JSON: only
  JSON-compatible syntax, no comments or expressions (trailing commas are fine).
- `src/js-resources/`: Images inlined into the config page through `resource:<file>` placeholders.
- `src/js-modern/`: Modern JavaScript source (ES6+).
  - `config/`: Settings access and custom config page code.
  - `plugins/`: Reads data of Pebble app plugins for the complication rows.
  - `weather/`: Weather provider implementations.
  - `generated/`: Auto-generated JS helpers (Do not edit).
- `scripts/`: Build and utility scripts (Python).
- `tests/`: Unity (C) and Jest (JS) test suites.

# Permissions

The Pebble app blocks everything that `pebble.usesPermissions` in `package.json` doesn't declare: network requests to
other domains, the location and health data. The emulator only logs a warning. Declare a permission in the same change
that needs it, with a `reason` for the user. `just check-bundle` fails if one is missing.

# Platform Limitations

## Watch Hardware (C)

- **Stack Size**: Extremely limited. Avoid large local arrays and deep recursion. Use heap allocation (`malloc`) for large structures.
- **Memory**: Be mindful of heap fragmentation.
- **Persistence**: Data per key must be limited to 256 bytes. Split larger data across several keys, like the weather
  forecast in `src/c/weather/weather_data.c`.
- **Whole pixels**: All dots of a text must have the same size, and all gaps too. Choose whole dot
  and gap sizes that fit (`dot_metrics_scale()`), instead of scaling to the exact size and rounding every position. Check
  it for all screen sizes, like `row_width_test.c`.
- **Consistent dots**: The dots and gaps should look the same in all rows, only the time is bigger. Text that is too wide
  first gets less space between its characters, then narrower gaps, and only then smaller dots
  (`dotted_text_layers_fit_width()`).
- **Color**: `diorite` and `flint` are black and white. Guard color-only code with `#if defined(PBL_COLOR)`.
- **Rows**: Only `emery` shows up to 7 rows, all other platforms are limited to 5.
- **Round**: `gabbro` is round (`PBL_ROUND`). `watch_layout.c` fits the rows into the circle. Use `ROW_ALIGNMENT` and
  `row_content_x()` to align the content of a row, instead of assuming the right edge.

## App-Side (JavaScript)

- **Limited Environment**: No Node.js built-ins. Use standard ES5/ES6 features.
- **Dependencies**: NO external dependencies allowed in the final JS bundle, except for `@rebble/clay` for the config page. Babel transpiles modern features, but do not add new
  `npm` packages to the logic.
- **Clay events**: `index.js` handles `showConfiguration` and `webviewclosed` itself (`autoHandleEvents: false`), because
  the settings have to reach the watch before the weather. The watch drops messages while it is busy: always send with
  `sendDictToWatch()`, which queues them.
- **Launch**: The phone acknowledges messages of the watch before its JavaScript runs, but they are lost. So `index.js`
  sends `PhoneReady`, and the watch then repeats all requests that were not answered.
- **Plugins**: `plugins/complications.js` reads the selected or preferred readings with `Pebble.subscribeToSource()` and
  sends one text per complication row, in `ComplicationTexts`. `plugins/reading_options.js` adds the readings of the
  installed plugins to the config page when it is opened. `toDotText()` only lets characters through that the dot font of
  the watch has. The emulator has sample data for the built-in plugins.
- **Weather**: All temperatures are sent and stored in tenths of a degree Celsius. The watch converts and rounds them.
  The phone doesn't cache weather data. The watch stores it and only requests it when it is outdated.
- **Preview of the settings**: The config page sends its changes with `Pebble.sendMessage('pkjs', ...)` (`startPreview()`
  in `custom-clay.js`), `index.js` receives them as `configmessage` and shows them on the watch. Neither the phone nor the
  watch (`SettingsPreview`) stores them. The app doesn't tell when the page is closed, so the page repeats its message and
  the preview ends without it. Older versions of the Pebble app and the emulator don't have this. New settings that the
  phone uses for the weather belong into `isWeatherSetting()` in `config.js`.
- **Config page code**: Clay serializes the function in `src/js-modern/config/custom-clay.js` to source text and runs it
  in the config page's webview. It also hides the items that have no effect because of another setting. It must be
  self-contained: imports and module variables don't exist there. `tests/js/config/custom-clay.test.js` checks that,
  also for the minified code.

# Codestyle

## C

- Use `const` for variables and parameters where possible (except Pebble SDK callbacks).
- Use descriptive naming following `snake_case`.

## JavaScript

- Prefer `let`/`const` over `var`.
- Use `camelCase` for functions and variables, `PascalCase` for classes.
- Use JSDoc for all functions to provide type information to CLion: `/** @param {type} name - description */`.
- Explicitly define return types in JSDoc.
