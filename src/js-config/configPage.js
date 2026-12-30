export default [
    {
        "type": "heading",
        "defaultValue": "Watchface No. 2"
    },
    {
        "type": "markdown",
        "defaultValue": "<div style='text-align: center; margin: 0.5rem 0;'><img src='resource:2026-06-20-20-55-46.png' alt='Watchface Logo' style='max-width: 100%; height: auto;'></div>"
    },
    {
        "type": "section",
        "items": [
            {
                "type": "heading",
                "defaultValue": "Row Layout"
            },
            {
                "type": "markdown",
                "defaultValue": "Choose what each row should display."
            },
            {
                "type": "slider",
                "capabilities": ["PLATFORM_EMERY"],
                "messageKey": "LayoutRowCount",
                "defaultValue": 6,
                "label": "Row Count",
                "description": "Total visible rows",
                "min": 5,
                "max": 7,
                "step": 1
            },
            {
                "type": "subheader",
                "defaultValue": "Row Widget Selection"
            },
            {
                "type": "select",
                "messageKey": "Row0Widget",
                "defaultValue": 6,
                "label": "Row 1",
                "options": [
                    {"label": "Weather", "value": 0},
                    {"label": "Date", "value": 1},
                    {"label": "Time", "value": 2},
                    {"label": "Stepcount", "value": 3},
                    {"label": "Battery", "value": 4},
                    {"label": "Heartrate", "value": 5},
                    {"label": "Weather Forecast", "value": 6},
                    {"label": "Complication (Plugin)", "value": 7},
                    {"label": "Steps, Heartrate during Activity", "value": 8},
                ]
            },
            {
                "type": "select",
                "messageKey": "Row0Complication",
                "id": "row0_complication",
                "defaultValue": "auto",
                "label": "Row 1 Data",
                "options": [
                    {"label": "Automatic", "value": "auto"},
                ]
            },
            {
                "type": "select",
                "messageKey": "Row0ComplicationEntry",
                "id": "row0_complication_entry",
                "defaultValue": 0,
                "label": "Row 1 Entry",
                "description": "If there are several, like events or weather locations",
                "options": [
                    {"label": "First", "value": 0},
                    {"label": "Second", "value": 1},
                    {"label": "Third", "value": 2},
                    {"label": "Fourth", "value": 3},
                    {"label": "Fifth", "value": 4},
                ]
            },
            {
                "type": "select",
                "messageKey": "Row1Widget",
                "defaultValue": 0,
                "label": "Row 2",
                "options": [
                    {"label": "Weather", "value": 0},
                    {"label": "Date", "value": 1},
                    {"label": "Time", "value": 2},
                    {"label": "Stepcount", "value": 3},
                    {"label": "Battery", "value": 4},
                    {"label": "Heartrate", "value": 5},
                    {"label": "Weather Forecast", "value": 6},
                    {"label": "Complication (Plugin)", "value": 7},
                    {"label": "Steps, Heartrate during Activity", "value": 8},
                ]
            },
            {
                "type": "select",
                "messageKey": "Row1Complication",
                "id": "row1_complication",
                "defaultValue": "auto",
                "label": "Row 2 Data",
                "options": [
                    {"label": "Automatic", "value": "auto"},
                ]
            },
            {
                "type": "select",
                "messageKey": "Row1ComplicationEntry",
                "id": "row1_complication_entry",
                "defaultValue": 0,
                "label": "Row 2 Entry",
                "description": "If there are several, like events or weather locations",
                "options": [
                    {"label": "First", "value": 0},
                    {"label": "Second", "value": 1},
                    {"label": "Third", "value": 2},
                    {"label": "Fourth", "value": 3},
                    {"label": "Fifth", "value": 4},
                ]
            },
            {
                "type": "select",
                "messageKey": "Row2Widget",
                "defaultValue": 2,
                "label": "Row 3",
                "options": [
                    {"label": "Weather", "value": 0},
                    {"label": "Date", "value": 1},
                    {"label": "Time", "value": 2},
                    {"label": "Stepcount", "value": 3},
                    {"label": "Battery", "value": 4},
                    {"label": "Heartrate", "value": 5},
                    {"label": "Weather Forecast", "value": 6},
                    {"label": "Complication (Plugin)", "value": 7},
                    {"label": "Steps, Heartrate during Activity", "value": 8},
                ]
            },
            {
                "type": "select",
                "messageKey": "Row2Complication",
                "id": "row2_complication",
                "defaultValue": "auto",
                "label": "Row 3 Data",
                "options": [
                    {"label": "Automatic", "value": "auto"},
                ]
            },
            {
                "type": "select",
                "messageKey": "Row2ComplicationEntry",
                "id": "row2_complication_entry",
                "defaultValue": 0,
                "label": "Row 3 Entry",
                "description": "If there are several, like events or weather locations",
                "options": [
                    {"label": "First", "value": 0},
                    {"label": "Second", "value": 1},
                    {"label": "Third", "value": 2},
                    {"label": "Fourth", "value": 3},
                    {"label": "Fifth", "value": 4},
                ]
            },
            {
                "type": "select",
                "messageKey": "Row3Widget",
                "defaultValue": 1,
                "label": "Row 4",
                "options": [
                    {"label": "Weather", "value": 0},
                    {"label": "Date", "value": 1},
                    {"label": "Time", "value": 2},
                    {"label": "Stepcount", "value": 3},
                    {"label": "Battery", "value": 4},
                    {"label": "Heartrate", "value": 5},
                    {"label": "Weather Forecast", "value": 6},
                    {"label": "Complication (Plugin)", "value": 7},
                    {"label": "Steps, Heartrate during Activity", "value": 8},
                ]
            },
            {
                "type": "select",
                "messageKey": "Row3Complication",
                "id": "row3_complication",
                "defaultValue": "auto",
                "label": "Row 4 Data",
                "options": [
                    {"label": "Automatic", "value": "auto"},
                ]
            },
            {
                "type": "select",
                "messageKey": "Row3ComplicationEntry",
                "id": "row3_complication_entry",
                "defaultValue": 0,
                "label": "Row 4 Entry",
                "description": "If there are several, like events or weather locations",
                "options": [
                    {"label": "First", "value": 0},
                    {"label": "Second", "value": 1},
                    {"label": "Third", "value": 2},
                    {"label": "Fourth", "value": 3},
                    {"label": "Fifth", "value": 4},
                ]
            },
            {
                "type": "select",
                "messageKey": "Row4Widget",
                "defaultValue": 4,
                "platformDefaultValues": {"gabbro": 8, "emery": 8},
                "label": "Row 5",
                "options": [
                    {"label": "Weather", "value": 0},
                    {"label": "Date", "value": 1},
                    {"label": "Time", "value": 2},
                    {"label": "Stepcount", "value": 3},
                    {"label": "Battery", "value": 4},
                    {"label": "Heartrate", "value": 5},
                    {"label": "Weather Forecast", "value": 6},
                    {"label": "Complication (Plugin)", "value": 7},
                    {"label": "Steps, Heartrate during Activity", "value": 8},
                ]
            },
            {
                "type": "select",
                "messageKey": "Row4Complication",
                "id": "row4_complication",
                "defaultValue": "auto",
                "label": "Row 5 Data",
                "options": [
                    {"label": "Automatic", "value": "auto"},
                ]
            },
            {
                "type": "select",
                "messageKey": "Row4ComplicationEntry",
                "id": "row4_complication_entry",
                "defaultValue": 0,
                "label": "Row 5 Entry",
                "description": "If there are several, like events or weather locations",
                "options": [
                    {"label": "First", "value": 0},
                    {"label": "Second", "value": 1},
                    {"label": "Third", "value": 2},
                    {"label": "Fourth", "value": 3},
                    {"label": "Fifth", "value": 4},
                ]
            },
            {
                "type": "select",
                "capabilities": ["PLATFORM_EMERY"],
                "messageKey": "Row5Widget",
                "defaultValue": 8,
                "platformDefaultValues": {"emery": 4},
                "label": "Row 6",
                "options": [
                    {"label": "Weather", "value": 0},
                    {"label": "Date", "value": 1},
                    {"label": "Time", "value": 2},
                    {"label": "Stepcount", "value": 3},
                    {"label": "Battery", "value": 4},
                    {"label": "Heartrate", "value": 5},
                    {"label": "Weather Forecast", "value": 6},
                    {"label": "Complication (Plugin)", "value": 7},
                    {"label": "Steps, Heartrate during Activity", "value": 8},
                ]
            },
            {
                "type": "select",
                "capabilities": ["PLATFORM_EMERY"],
                "messageKey": "Row5Complication",
                "id": "row5_complication",
                "defaultValue": "auto",
                "label": "Row 6 Data",
                "options": [
                    {"label": "Automatic", "value": "auto"},
                ]
            },
            {
                "type": "select",
                "capabilities": ["PLATFORM_EMERY"],
                "messageKey": "Row5ComplicationEntry",
                "id": "row5_complication_entry",
                "defaultValue": 0,
                "label": "Row 6 Entry",
                "description": "If there are several, like events or weather locations",
                "options": [
                    {"label": "First", "value": 0},
                    {"label": "Second", "value": 1},
                    {"label": "Third", "value": 2},
                    {"label": "Fourth", "value": 3},
                    {"label": "Fifth", "value": 4},
                ]
            },
            {
                "type": "select",
                "capabilities": ["PLATFORM_EMERY"],
                "messageKey": "Row6Widget",
                "defaultValue": 5,
                "label": "Row 7",
                "options": [
                    {"label": "Weather", "value": 0},
                    {"label": "Date", "value": 1},
                    {"label": "Time", "value": 2},
                    {"label": "Stepcount", "value": 3},
                    {"label": "Battery", "value": 4},
                    {"label": "Heartrate", "value": 5},
                    {"label": "Weather Forecast", "value": 6},
                    {"label": "Complication (Plugin)", "value": 7},
                    {"label": "Steps, Heartrate during Activity", "value": 8},
                ]
            },
            {
                "type": "select",
                "capabilities": ["PLATFORM_EMERY"],
                "messageKey": "Row6Complication",
                "id": "row6_complication",
                "defaultValue": "auto",
                "label": "Row 7 Data",
                "options": [
                    {"label": "Automatic", "value": "auto"},
                ]
            },
            {
                "type": "select",
                "capabilities": ["PLATFORM_EMERY"],
                "messageKey": "Row6ComplicationEntry",
                "id": "row6_complication_entry",
                "defaultValue": 0,
                "label": "Row 7 Entry",
                "description": "If there are several, like events or weather locations",
                "options": [
                    {"label": "First", "value": 0},
                    {"label": "Second", "value": 1},
                    {"label": "Third", "value": 2},
                    {"label": "Fourth", "value": 3},
                    {"label": "Fifth", "value": 4},
                ]
            },
            {
                "type": "subheader",
                "capabilities": ["ROUND"],
                "defaultValue": "Dot Rings"
            },
            {
                "type": "select",
                "capabilities": ["ROUND"],
                "messageKey": "DotRing",
                "defaultValue": 1,
                "label": "Outer Ring",
                "options": [
                    {"label": "Off", "value": 0},
                    {"label": "Battery", "value": 1},
                    {"label": "Step Goal", "value": 2},
                    {"label": "Seconds", "value": 3},
                ]
            },
            {
                "type": "select",
                "capabilities": ["ROUND"],
                "messageKey": "DotRing2",
                "defaultValue": 0,
                "label": "Second Ring",
                "options": [
                    {"label": "Off", "value": 0},
                    {"label": "Battery", "value": 1},
                    {"label": "Step Goal", "value": 2},
                    {"label": "Seconds", "value": 3},
                ]
            },
            {
                "type": "select",
                "capabilities": ["ROUND"],
                "messageKey": "DotRing3",
                "defaultValue": 0,
                "label": "Third Ring",
                "description": "Rings of 60 dots along the edge of the screen. Every additional ring makes the rows narrower. A ring for the seconds replaces the line below the time, and follows the setting \"Seconds\". If that is off, it shows them when you move your wrist.",
                "options": [
                    {"label": "Off", "value": 0},
                    {"label": "Battery", "value": 1},
                    {"label": "Step Goal", "value": 2},
                    {"label": "Seconds", "value": 3},
                ]
            },
            {
                "type": "slider",
                "capabilities": ["ROUND"],
                "messageKey": "StepGoal",
                "defaultValue": 10000,
                "label": "Step Goal",
                "description": "Steps per day that fill a ring that shows the step goal",
                "min": 1000,
                "max": 30000,
                "step": 500
            }
        ]
    },
    {
        "type": "section",
        "items": [
            {
                "type": "heading",
                "defaultValue": "Widget-Specific Settings"
            },
            {
                "type": "text",
                "defaultValue": "Configure widget-specific behavior."
            },
            {
                "type": "subheader",
                "defaultValue": "Time"
            },
            {
                "type": "select",
                "messageKey": "TimeFont",
                "defaultValue": 2,
                "label": "Font",
                "description": "Only for the time, all other rows always use dots. The layout stays the same.",
                "options": [
                    {"label": "Dots", "value": 0},
                    {"label": "JetBrains Mono", "value": 1},
                    {"label": "LECO", "value": 2},
                ]
            },
            {
                "type": "select",
                "messageKey": "ShowSeconds",
                "defaultValue": 0,
                "label": "Seconds",
                "description": "A line of dots below the time that fills up every minute. Always showing it drains the battery faster.",
                "options": [
                    {"label": "Off", "value": 0},
                    {"label": "When moving the wrist or tapping", "value": 2},
                    {"label": "Always", "value": 1},
                ]
            },
            {
                "type": "toggle",
                "messageKey": "ShowAmPm",
                "label": "Show AM/PM",
                "description": "An A or a P next to the time. Only with the 12-hour clock, which is selected in the settings of the watch",
                "defaultValue": false
            },
            {
                "type": "subheader",
                "defaultValue": "Date"
            },
            {
                "type": "select",
                "messageKey": "DateFormat",
                "defaultValue": 0,
                "label": "Date Format",
                "options": [
                    {"label": "Day.Month (27.12)", "value": 0},
                    {"label": "Month/Day (12/27)", "value": 1},
                    {"label": "Day/Month (27/12)", "value": 2},
                ]
            },
            {
                "type": "toggle",
                "messageKey": "ShowYear",
                "label": "Show Year",
                "defaultValue": false
            },
            {
                "type": "toggle",
                "messageKey": "ShowWeekdayAbbreviation",
                "label": "Show Weekday",
                "defaultValue": false
            },
            {
                "type": "toggle",
                "messageKey": "WeekdayAbbreviationUppercase",
                "label": "Weekday in CAPS (MO, TU, WE, etc.)",
                "defaultValue": false
            },
            {
                "type": "toggle",
                "messageKey": "DateZeroPadding",
                "label": "Zero Padding of Date Values (e.g., 01.01.26 vs. 1.1.26)",
                "defaultValue": true
            },
            {
                "type": "subheader",
                "defaultValue": "Complication"
            },
            {
                "type": "markdown",
                "defaultValue": "Shows data from the plugins of the Pebble app, like your phone's battery or your next event. Select the data below each Complication row above.<br><b>Automatic</b> shows your preferred readings in their order: the first such row the first reading, and so on. Choose them in the Pebble app: <b>Settings → Plugins → Complications</b>."
            },
            {
                "type": "subheader",
                "defaultValue": "Weather"
            },
            {
                "type": "text",
                "defaultValue": "This watchface uses https://open-meteo.com/"
            },
            {
                "type": "select",
                "messageKey": "TemperatureUnit",
                "defaultValue": 0,
                "label": "Temperature Unit",
                "options": [
                    {"label": "Celsius", "value": 0},
                    {"label": "Fahrenheit", "value": 1},
                ]
            },
            {
                "type": "toggle",
                "messageKey": "WeatherUseApparentTemp",
                "label": "Use Apparent Temperature",
                "description": "Show apparent temperature (feels like) instead of actual temperature.",
                "defaultValue": true
            },
            {
                "type": "select",
                "messageKey": "WeatherSlot1",
                "defaultValue": 2,
                "label": "Left Slot",
                "options": [
                    {"label": "None", "value": 0},
                    {"label": "Current Temp", "value": 1},
                    {"label": "Max Temp", "value": 2},
                    {"label": "Min Temp", "value": 3}
                ]
            },
            {
                "type": "select",
                "messageKey": "WeatherSlot2",
                "defaultValue": 1,
                "label": "Middle Slot",
                "options": [
                    {"label": "None", "value": 0},
                    {"label": "Current Temp", "value": 1},
                    {"label": "Max Temp", "value": 2},
                    {"label": "Min Temp", "value": 3}
                ]
            },
            {
                "type": "select",
                "messageKey": "WeatherSlot3",
                "defaultValue": 3,
                "label": "Right Slot",
                "options": [
                    {"label": "None", "value": 0},
                    {"label": "Current Temp", "value": 1},
                    {"label": "Max Temp", "value": 2},
                    {"label": "Min Temp", "value": 3}
                ]
            },
            {
                "type": "subheader",
                "defaultValue": "Weather Forecast"
            },
            {
                "type": "slider",
                "messageKey": "SliderWeatherForecastPreviewHoursCount",
                "defaultValue": 6,
                "label": "Weather Forecast Preview Hours",
                "description": "Number of hours to display in the graph",
                "min": 1,
                "max": 24,
                "step": 1
            },
            {
                "type": "slider",
                "messageKey": "WeatherUpdateIntervalMinutes",
                "defaultValue": 60,
                "label": "Weather Data Lifetime",
                "description": "The duration (in minutes) to keep weather data before it is considered outdated and a fresh fetch is attempted. If a fetch fails, a retry is made periodically, or immediately when the watchface restarts.",
                "min": 15,
                "max": 180,
                "step": 15
            },
            {
                "type": "subheader",
                "defaultValue": "Battery"
            },
            {
                "type": "slider",
                "messageKey": "LowBatteryThreshold",
                "defaultValue": 30,
                "label": "Low Battery Threshold (%)",
                "description": "The battery bar will change color when the battery level is at or below this value.",
                "min": 0,
                "max": 30,
                "step": 5
            },
            {
                "type": "slider",
                "messageKey": "BatteryWidth",
                "defaultValue": 100,
                "label": "Battery Widget Width (%)",
                "description": "Select the percentage of available width to utilize for the battery bar.",
                "min": 1,
                "max": 100,
                "step": 1
            }
        ]
    },
    {
        "type": "section",
        "items": [
            {
                "type": "heading",
                "defaultValue": "Dotted Font Settings"
            },
            {
                "type": "markdown",
                "defaultValue": "These settings define the <b>base shape</b> of the dotted characters. They apply regardless of scaling mode."
            },
            {
                "type": "slider",
                "messageKey": "SliderDigitWidth",
                "defaultValue": 4,
                "label": "Digit Width",
                "description": "Number of vertical dot columns used per digit.",
                "min": 3,
                "max": 5,
                "step": 1
            },
            {
                "type": "slider",
                "messageKey": "SliderDotWidth",
                "defaultValue": 3,
                "label": "Dot Width",
                "description": "Internal width of a single dot.",
                "min": 1,
                "max": 5,
                "step": 1
            },
            {
                "type": "slider",
                "messageKey": "SliderDotHeight",
                "defaultValue": 3,
                "label": "Dot Height",
                "description": "Internal height of a single dot.",
                "min": 1,
                "max": 5,
                "step": 1
            },
            {
                "type": "slider",
                "messageKey": "SliderDotHorizontalGap",
                "defaultValue": 3,
                "label": "Horizontal Gap",
                "description": "Internal space between dots horizontally.",
                "min": 1,
                "max": 5,
                "step": 1
            },
            {
                "type": "slider",
                "messageKey": "SliderDotVerticalGap",
                "defaultValue": 3,
                "label": "Vertical Gap",
                "description": "Internal space between dots vertically.",
                "min": 1,
                "max": 5,
                "step": 1
            },
            {
                "type": "subheader",
                "defaultValue": "Scaling & Layout"
            },
            {
                "type": "toggle",
                "messageKey": "ToggleDotAutoScale",
                "label": "Enable Auto Scale",
                "defaultValue": true
            },
            {
                "type": "markdown",
                "defaultValue": "When <b>Auto Scale</b> is <b>Enabled</b>:<ul><li>Widgets automatically stretch to fill the available row height.</li><li>Spacing between rows is balanced automatically.</li><li>Use the <b>Time Row Size Ratio</b> below to control the clock's relative size.</li></ul>"
            },
            {
                "type": "slider",
                "messageKey": "SliderTimeRowRatioPercent",
                "defaultValue": 120,
                "platformDefaultValues": {"emery": 130},
                "label": "Time Row Size Ratio (%)",
                "description": "Relative size of the Time row (e.g., 120% means the clock is 20% larger than other rows).",
                "min": 100,
                "max": 300,
                "step": 10
            },
            {
                "type": "markdown",
                "defaultValue": "When <b>Auto Scale</b> is <b>Disabled</b>:<ul><li>Widgets use the <b>Manual Scale</b> factor below.</li><li>Dot sizes remain uniform across all widgets (<b>Pixel Perfect</b>).</li></ul>"
            },
            {
                "type": "slider",
                "messageKey": "SliderDotScaleFactorPercent",
                "defaultValue": 100,
                "label": "Manual Scale (%)",
                "description": "Global multiplier for the base font metrics.",
                "min": 50,
                "max": 300,
                "step": 5
            }
        ]
    },
    {
        "type": "section",
        "items": [
            {
                "type": "heading",
                "defaultValue": "Theme"
            },
            {
                "type": "radiogroup",
                "messageKey": "Theme",
                "label": "Theme",
                "defaultValue": "LIGHT",
                "options": [
                    {
                        "label": "Light - Black on White Background",
                        "value": "LIGHT"
                    },
                    {
                        "label": "Dark - White on Black Background",
                        "value": "DARK"
                    },
                    {
                        "label": "Ocean, Light",
                        "value": "OCEAN_L"
                    },
                    {
                        "label": "Ocean, Dark",
                        "value": "OCEAN_D"
                    },
                    {
                        "label": "Ember, Light",
                        "value": "EMBER_L"
                    },
                    {
                        "label": "Ember, Dark",
                        "value": "EMBER_D"
                    },
                    {
                        "label": "Terminal, Light",
                        "value": "TERM_L"
                    },
                    {
                        "label": "Terminal, Dark",
                        "value": "TERM_D"
                    },
                    {
                        "label": "Neon, Light",
                        "value": "NEON_L"
                    },
                    {
                        "label": "Neon, Dark",
                        "value": "NEON_D"
                    },
                    {
                        "label": "Prism, Light",
                        "value": "PRISM_L"
                    },
                    {
                        "label": "Prism, Dark",
                        "value": "PRISM_D"
                    },
                    {
                        "label": "Custom - see below",
                        "value": "CUSTOM"
                    }
                ]
            },
            {
                "type": "markdown",
                "capabilities": ["BW"],
                "defaultValue": "Your watch is black and white. It shows the <b>Light</b> or <b>Dark</b> theme instead of Ocean, Ember, Terminal, Neon and Prism."
            },
            {
                "type": "slider",
                "capabilities": ["COLOR"],
                "messageKey": "ThemeContrast",
                "defaultValue": 1,
                "label": "Contrast",
                "description": "1 shows the colors of the theme. Higher values make the background and the text differ more, which helps in dim light.",
                "min": 1,
                "max": 3,
                "step": 1
            },
            {
                "type": "slider",
                "capabilities": ["COLOR"],
                "messageKey": "ThemeIntensity",
                "defaultValue": 3,
                "label": "Color Intensity",
                "description": "3 shows the colors of the theme. Lower values are paler, down to gray at 1. Higher values are more vivid.",
                "min": 1,
                "max": 5,
                "step": 1
            }
        ]
    },
    {
        "type": "section",
        "items": [
            {
                "type": "heading",
                "defaultValue": "Colors"
            },
            {
                "type": "markdown",
                "defaultValue": "Select the <b>Custom</b> theme in the section above to choose your own colors."
            },
            {
                "type": "subheader",
                "group": "colors",
                "defaultValue": "General"
            },
            {
                "type": "color",
                "group": "colors",
                "messageKey": "BackgroundColor",
                "defaultValue": "0x000000",
                "label": "Background"
            },
            {
                "type": "subheader",
                "group": "colors",
                "defaultValue": "Time & Date"
            },
            {
                "type": "color",
                "group": "colors",
                "messageKey": "TimeTextColor",
                "defaultValue": "0xFFFFFF",
                "label": "Time"
            },
            {
                "type": "color",
                "group": "colors",
                "messageKey": "DateTextColor",
                "defaultValue": "0xFFFFFF",
                "label": "Date"
            },
            {
                "type": "color",
                "group": "colors",
                "messageKey": "WeekdayTextColor",
                "defaultValue": "0xFFAA55",
                "label": "Weekday"
            },
            {
                "type": "color",
                "group": "colors",
                "messageKey": "DateSeparatorColor",
                "defaultValue": "0xAAAAAA",
                "label": "Date Separator"
            },
            {
                "type": "subheader",
                "group": "colors",
                "defaultValue": "Battery"
            },
            {
                "type": "color",
                "group": "colors",
                "messageKey": "BatteryFrameColor",
                "defaultValue": "0xFFFFFF",
                "label": "Frame"
            },
            {
                "type": "color",
                "group": "colors",
                "messageKey": "BatteryFillColor",
                "defaultValue": "0xFFFFAA",
                "label": "Bar"
            },
            {
                "type": "color",
                "group": "colors",
                "messageKey": "BatteryLowColor",
                "defaultValue": "0xFF0000",
                "label": "Bar (Low Battery)"
            },
            {
                "type": "subheader",
                "group": "colors",
                "defaultValue": "Weather"
            },
            {
                "type": "color",
                "group": "colors",
                "messageKey": "WeatherMaxTempColor",
                "defaultValue": "0xFF0000",
                "label": "Max Temperature"
            },
            {
                "type": "color",
                "group": "colors",
                "messageKey": "WeatherCurrentTempColor",
                "defaultValue": "0xFFFFFF",
                "label": "Current Temperature"
            },
            {
                "type": "color",
                "group": "colors",
                "messageKey": "WeatherMinTempColor",
                "defaultValue": "0x00AAFF",
                "label": "Min Temperature"
            },
            {
                "type": "color",
                "group": "colors",
                "messageKey": "WeatherSeparatorColor",
                "defaultValue": "0xAAAAAA",
                "label": "Separator"
            },
            {
                "type": "subheader",
                "group": "colors",
                "defaultValue": "Weather Forecast"
            },
            {
                "type": "color",
                "group": "colors",
                "messageKey": "WeatherTextColor",
                "defaultValue": "0xFFFFFF",
                "label": "Weather Forecast"
            },
            {
                "type": "color",
                "group": "colors",
                "messageKey": "WeatherAxisTickColor",
                "defaultValue": "0x555555",
                "label": "Hour Ticks"
            },
            {
                "type": "color",
                "group": "colors",
                "messageKey": "WeatherIndicatorColor",
                "defaultValue": "0xAAAAAA",
                "label": "Current Time Indicator"
            },
            {
                "type": "subheader",
                "group": "colors",
                "capabilities": ["COLOR"],
                "defaultValue": "Forecast Graph Colors"
            },
            {
                "type": "markdown",
                "group": "colors",
                "capabilities": ["COLOR"],
                "defaultValue": "These colors define the <b>gradient stops</b> used in the Weather Forecast graph. Colors are interpolated based on the value."
            },
            {
                "type": "text",
                "group": "colors",
                "capabilities": ["COLOR"],
                "defaultValue": "--- Temperature Gradient Stops ---"
            },
            {
                "type": "color",
                "group": "colors",
                "capabilities": ["COLOR"],
                "messageKey": "ForecastTempColorM10",
                "defaultValue": "0x0055AA",
                "label": "-10°C / 14°F - Very cold"
            },
            {
                "type": "color",
                "group": "colors",
                "capabilities": ["COLOR"],
                "messageKey": "ForecastTempColor0",
                "defaultValue": "0x00AAFF",
                "label": "0°C / 32°F - Freezing / Ice"
            },
            {
                "type": "color",
                "group": "colors",
                "capabilities": ["COLOR"],
                "messageKey": "ForecastTempColor10",
                "defaultValue": "0x00FF00",
                "label": "10°C / 50°F - Cool / Nice"
            },
            {
                "type": "color",
                "group": "colors",
                "capabilities": ["COLOR"],
                "messageKey": "ForecastTempColor20",
                "defaultValue": "0xFFAA00",
                "label": "20°C / 68°F - Pleasant / Warm"
            },
            {
                "type": "color",
                "group": "colors",
                "capabilities": ["COLOR"],
                "messageKey": "ForecastTempColor30",
                "defaultValue": "0xFF5500",
                "label": "30°C / 86°F - Hot"
            },
            {
                "type": "color",
                "group": "colors",
                "capabilities": ["COLOR"],
                "messageKey": "ForecastTempColor40",
                "defaultValue": "0xFF0000",
                "label": "40°C / 104°F - Extremely hot"
            },
            {
                "type": "text",
                "group": "colors",
                "capabilities": ["COLOR"],
                "defaultValue": "--- Rain Gradient Stops ---"
            },
            {
                "type": "color",
                "group": "colors",
                "capabilities": ["COLOR"],
                "messageKey": "ForecastRainColor0",
                "defaultValue": "0xAAAAAA",
                "label": "0.0mm - None"
            },
            {
                "type": "color",
                "group": "colors",
                "capabilities": ["COLOR"],
                "messageKey": "ForecastRainColor3",
                "defaultValue": "0x00AAFF",
                "label": "0.3mm - Fine mist"
            },
            {
                "type": "color",
                "group": "colors",
                "capabilities": ["COLOR"],
                "messageKey": "ForecastRainColor10",
                "defaultValue": "0x0055AA",
                "label": "1.0mm - Light rain"
            },
            {
                "type": "color",
                "group": "colors",
                "capabilities": ["COLOR"],
                "messageKey": "ForecastRainColor50",
                "defaultValue": "0x0000FF",
                "label": "5.0mm - Moderate rain"
            },
            {
                "type": "color",
                "group": "colors",
                "capabilities": ["COLOR"],
                "messageKey": "ForecastRainColor100",
                "defaultValue": "0x000055",
                "label": "10.0mm - Heavy rain"
            },
            {
                "type": "subheader",
                "group": "colors",
                "defaultValue": "Stepcount"
            },
            {
                "type": "color",
                "group": "colors",
                "messageKey": "StepcountTextColor",
                "defaultValue": "0xAAFFAA",
                "label": "Text"
            },
            {
                "type": "subheader",
                "group": "colors",
                "defaultValue": "Heartrate"
            },
            {
                "type": "color",
                "group": "colors",
                "messageKey": "HeartrateTextColor",
                "defaultValue": "0xFF55AA",
                "label": "Text"
            },
            {
                "type": "subheader",
                "group": "colors",
                "defaultValue": "Complication"
            },
            {
                "type": "color",
                "group": "colors",
                "messageKey": "ComplicationTextColor",
                "defaultValue": "0xAAFFFF",
                "label": "Text"
            }
        ]
    },
    {
        "type": "section",
        "items": [
            {
                "type": "heading",
                "defaultValue": "Developer Options"
            },
            {
                "type": "text",
                "defaultValue": "Enable simulation mode to use bundled timeline.json weather data instead of live API requests."
            },
            {
                "type": "toggle",
                "messageKey": "WeatherUseSimulation",
                "label": "Use simulated weather data",
                "defaultValue": false
            },
            {
                "type": "button",
                "id": "clear_weather_cache_button",
                "defaultValue": "Clear Weather Cache",
                "primary": false
            },
            {
                "type": "toggle",
                "messageKey": "ClearWeatherCache",
                "label": "Clear Weather Cache on Save",
                "defaultValue": false,
                "id": "hidden_clear_cache"
            }
        ]
    },
    {
        "type": "submit",
        "defaultValue": "Save Settings"
    }
];
