# Watchface No. 2

A dot-styled, pixel-perfect, highly configurable watchface for the Pebble smartwatches.

[![Pebble Platform](https://img.shields.io/badge/platform-Pebble-orange.svg)](https://pebble-render.aru.dev/)
[![Build Status](https://img.shields.io/badge/build-passing-brightgreen.svg)]()
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

## Visual Showcase

Watchface No. 2 is designed to look clean, modern, and highly styled across all Pebble generations.

| Pebble Time 2 (emery) | Pebble 2 (diorite, dark & light) |
|:---:|:---:|
| <img src="/screenshots/framed_time_2_custom_scaled.png" width="240" alt="Pebble Time 2 preview"> | <img src="/screenshots/framed_diorite_dark.png" width="180" alt="Pebble 2 dark preview">&nbsp;&nbsp;<img src="/screenshots/framed_diorite_light.png" width="180" alt="Pebble 2 light preview"> |

## The Core Concept: Dynamic Pixel Rendering

Unlike traditional watchfaces, Watchface No. 2 **does not use a pre-rendered font**. Instead:

- Every digit (`0-9`), letter and separator is defined by a **boolean pixel matrix** with 5 rows.
- Gaps, dot sizes, and vertical/horizontal spaces are **interpolated and rendered dynamically at runtime**.
- This guarantees pixel-perfect rendering at any size or ratio and allows the font metrics to be customized directly from the settings page!

Check out [dotted_text_layer.c](./src/c/ui/layer/dotted_text_layer.c) and [pixel_matrix_drawer.h](./src/c/ui/graphics/pixel_matrix_drawer.h) to see how it works under the hood.

Text that is too wide for the screen is drawn with narrower gaps or smaller dots until it fits.

## Layout Customization

You have complete control over how many rows are shown and what each row contains.

- **Row Count Selector**: On the Pebble Time 2 (emery), set the watchface to display **5, 6, or 7 rows** (6 by default).
  All other watches show the first 5 rows.
- **Clear Spacing**: With auto-scale, the space between rows is always larger than the gaps between the dots, and largest around the time.
- **Round Screens**: On the Pebble Round 2 (gabbro), all rows are centered and use the width of the circle.
- **Widget Routing**: Freely map any widget to any row.

### Default Row Configuration
| Row | Default Widget | Description |
|:---:|:---|:---|
| **1** | Weather Forecast | Displays the hourly forecast graph (temperature & rain) |
| **2** | Weather | Left/Middle/Right slots showing configurable temperatures |
| **3** | Time | The clock display (supports 12h/24h) |
| **4** | Date | Customizable date representation with weekday |
| **5** | Battery Bar | Charge level bar with animations |
| **6** | Steps, Heartrate during Activity | Daily steps, or the heart rate while you are active |
| **7** | Heartrate | Real-time heart rate bpm indicator |

On the Pebble Time 2, rows 5 and 6 are swapped: the steps are above the battery bar.

## Feature-Rich Widgets

Every widget is highly configurable to suit your information needs:

### 🕒 Time Widget
* Supports standard `12h` or `24h` time formatting, with an optional **AM/PM** marker (an `A` or a `P`).
* **Seconds** adds a line of dots below the time that fills up every minute: always (drains the battery faster), or only for 10 seconds after you move your wrist or tap the watch.

### 📅 Date Widget
* Shows the day and month, and optionally the year and weekday.
* **Separated Colors**: Configure the text color for the date, weekday name, and separator independently.
* **Date Format**: `27.12`, `12/27` or `27/12`.
* **Zero Padding**: Toggle between `01.01` and `1.1` format.
* **Weekday**: Toggle the two-letter weekday (e.g. `Mo`, `Tu`) and enforce UPPERCASE formatting.

### 🌤️ Weather Widget (Powered by Open-Meteo)
* Features **3 customizable slots** (Left, Middle, Right).
* Assign **Current Temperature**, **Max Temp**, or **Min Temp** to any slot, or leave it empty.
* Shows the temperature in **Celsius or Fahrenheit**.
* Separators between slots can be customized with their own color.

### 🧩 Complication Widget (Pebble Plugins)
* Shows data from the **plugins** of the Pebble app: your phone's battery, your next event, or anything a plugin from the Pebble appstore offers.
* **Select the data** of every Complication row on the settings page. It lists everything that your installed plugins offer.
* **Automatic** rows show your preferred readings: the first such row the first reading, the second row the next one, and so on. Choose them in the Pebble app: **Settings → Plugins → Complications**.
* Needs version 2.0.0 or later of the Pebble app.

### 📈 Weather Forecast Graph Widget
* Displays a detailed graphical view of the forecast over a **1 to 24-hour preview window**.
* Renders a custom **temperature curve** and **precipitation bar graph**.
* On color watches, features **color-coded gradient stops** for both temperature (from -10°C to 40°C) and rain levels (0mm to 10mm+) which interpolate dynamically.
* Indicates the current hour with a customizable vertical marker line.

### ⭕ Dot Rings (Pebble Round 2)
* Up to three rings of 60 dots along the edge of the round screen show the **battery level**, the progress to your **step goal** or the **seconds**. Every additional ring makes the rows narrower.
* The default 5th row shows the steps instead of the battery bar there.

<img src="/screenshots/dot_rings.png" width="800" alt="One, two and three rings on the Pebble Round 2">

### 👟 Step Count Widget
* Displays your daily steps tracked directly through Pebble Health.
* Customizable color mapping to blend in with your theme.

### 💓 Heart Rate Widget
* Displays the current heart rate in bpm from Pebble Health, on watches with a heart rate sensor (Pebble 2 and Pebble Time 2).
* The **Steps, Heartrate during Activity** row shows your steps, and switches to the heart rate with a small heart while the watch detects a walk or a run, or a workout is running.

### 🔋 Battery Bar Widget
* Features a clean border frame and charge level indicator.
* Smooth **charging animations** when plugged in.
* Configurable **Low Battery Threshold** (0% to 30%) with a dedicated low-power color state.
* **Custom Width**: A high-precision slider allows you to restrict the battery bar to any width from **1% to 100%** of the screen.

## Design, Themes & Fonts

### Auto-Scaling & Pixel-Perfect Modes
* **Auto-Scale (Enabled)**: Widgets automatically expand to fill available height and distribute spacing. Adjust the **Time Row Size Ratio (%)** to make the time display up to 3x larger than other widgets (120% by default, 130% on the Pebble Time 2).
* **Auto-Scale (Disabled)**: Widgets maintain uniform dot sizes globally for a pixel-perfect, consistent grid aesthetic. Adjust the size with a **Manual Scale (%)** slider.

### Time Font
The time can be drawn with a different font than the other rows, which always use dots:
* **Dots**: The dot font without gaps.
* **JetBrains Mono**: The bold font of a code editor, with strokes about as thick as the dots.
* **LECO**: The angular font of the watch's own apps (default). It only exists in a few sizes, so the time is smaller with it on the watches with a small screen.

The font never changes the layout: the digits fill the same row as the dots.

<img src="/screenshots/time_font.png" width="600" alt="The time with dots and with JetBrains Mono on three watches">

### Base Font Metrics Configuration
Fine-tune the character style:
* **Digit Width**: 3 to 5 dot columns.
* **Dot Dimension**: Customizable dot width and dot height (1 to 5 pixels).
* **Gap Spacing**: Configurable vertical and horizontal gaps between dots.

### Live Settings
* Every change on the settings page shows on your watch **right away** as a preview. **Save** keeps the changes, leaving the page without saving brings back your settings.
* A small button next to **Save** keeps the **backlight** of the watch on while you adjust the colors.
* The preview needs version 2.0.0 or later of the Pebble app. With older versions, the watch changes when you save.

### Colors & Themes
* **Light Theme**: Black dots on white background.
* **Dark Theme**: White dots on black background.
* **Color Presets**: Each one has a variant with a light and one with a dark background. Black and white watches show the Light or Dark theme instead.
  * **Ocean**: Blues and cyans, with coral for heat and warnings.
  * **Ember**: Glowing coals on black, or dark red ink on cream paper.
  * **Terminal**: The green phosphor of an old monitor, or the green LCD of an old handheld.
  * **Neon**: Magenta and cyan on purple, or purple ink on white.
  * **Prism**: Neutral text, and an own color for each widget.
* **Contrast & Color Intensity**: Adjust the colors of any theme to your taste and to the display of your watch, from gray to vivid. The text stays readable at every setting.
* **Custom Theme**: Customize every single color element including background, text, separators, battery states, weather values, and forecast chart gradients. (Refer to [COLORS.md](./COLORS.md) for Pebble's supported color palette).

<img src="/screenshots/theme_presets.png" width="800" alt="All color presets, with a light and a dark background">

<img src="/screenshots/color_adjustment.png" width="800" alt="The Ocean preset at every color intensity and contrast">

## Engineered for Pebble Hardware (Efficiency)

Watchface No. 2 is designed to run smoothly on original Pebble hardware with strict limits:
- **Deferred Weather Persistence**: To avoid wearing down the watch's flash storage, weather forecast data is kept in RAM and only written to flash memory during app de-initialization or when the watchface closes.
- **Smart Data Caching**: The watch keeps the weather forecast and only asks the phone for new data when it is older than the configured lifetime, saving battery on both devices.
- **Dynamic Config Tracking**: Checks the code version to avoid redundant settings synchronization requests on watch startup.

## Supported Platforms

Built natively for Pebble SDK 3 / 4, targeting:
* **basalt** (Pebble Time, Pebble Time Steel)
* **diorite** (Pebble 2, Pebble 2 SE)
* **flint** (Pebble 2 Duo, formerly Core 2 Duo)
* **emery** (Pebble Time 2, formerly Core Time 2)
* **gabbro** (Pebble Round 2)

## Development

The project uses a Python-based wrapper and Pebble SDK via a `Justfile` workflow.

### Setup
```shell
# Install dependencies
npm install

# Setup SDK & toolchain
just setup
```

### Build & Deploy
```shell
# Standard build (generates code and transpiles modern JS)
just build

# Clean and build
just clean && just build

# Deploy to emulator (e.g. Emery) with logs
just deploy debug emery
```

### Testing & Coverage
```shell
# Run all C and JS tests
just test

# Language-specific tests
just test-c
just test-js

# Run C and JS tests with coverage
just coverage
```

## Attributions

* **Inspiration**: Heavily inspired by the [TXTTMM](https://apps.repebble.com/684087b4212f070009e2488a) watchface. Please support the creators of TXTTMM for their design.
* **Font**: [JetBrains Mono](https://github.com/JetBrains/JetBrainsMono) (for the time), under the SIL Open Font License 1.1. See [resources/fonts](./resources/fonts) for the license.
* **Device Frame Generator**: Generated using [pebble-render](https://pebble-render.aru.dev/).

## License

MIT License - Copyright (c) 2017 Markus Ressel. See [LICENSE](./LICENSE) for full details.


