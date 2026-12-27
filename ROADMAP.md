# Roadmap

Planned work in the order it should happen. Each numbered step is one or more pull requests. Remove a step once it is
released, ideas without a decision go to the end.

## 1. Pebble Round 2 (`gabbro`)

260x260, round, 64 colors, no heart rate sensor.

- [x] **Layout:** the width of a row follows the circle, rows are centered. 5 rows, with the time in the middle by
  default.
- [x] **Disconnect marker** as an arc at the rim, the line at the left edge isn't visible on a round screen.
- [x] **Build, tests and CI** for `gabbro`.
- [ ] **Dot ring:** 60 dots along the rim that show the battery or the progress to the step goal. Separate pull request.

## 2. Settings

- [ ] **Color presets**, so that a colorful watchface doesn't need more than 30 color pickers.
- [ ] **Units and formats:** Fahrenheit, month before day, AM/PM marker.
- [ ] **Hide what has no effect:** colors without the Custom theme, colors on black and white watches, rows 6 and 7 on
  watches with 5 rows.
- [ ] **Max and Min temperature of the day.** They currently cover only the hours of the forecast preview.

## 3. Visuals

- [ ] **Icons** made of dots on the free left side of a row, so that steps and heart rate can be told apart.
- [ ] **Split rows** that show two short widgets next to each other.
- [ ] **Dotted forecast graph** on the grid of the dot font.
- [ ] **3 or 4 rows** for a larger time.

## 4. New data

- [ ] Weather condition. The message key and the storage exist, but are always empty.
- [ ] Step goal, sunrise and sunset, battery percentage.
- [ ] Vibrate when the phone disconnects.
- [ ] Move rows out of the way of the Timeline Quick View.

## Ideas

Second time zone, sleep and distance, automatic night theme, the rain of the next 12 hours on the dot ring.
