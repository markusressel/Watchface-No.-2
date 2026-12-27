import Settings from '../generated/settings';
import Persistence, {StorageKeys} from '../persistence';
import {logger} from '../logger';

/**
 *
 *                 "options": [
 *                     {"label": "Weather", "value": 0},
 *                     {"label": "Date", "value": 1},
 *                     {"label": "Time", "value": 2},
 *                     {"label": "Stepcount", "value": 3},
 *                     {"label": "Battery", "value": 4},
 *                     {"label": "Heartrate", "value": 5},
 *                     {"label": "Weather Forecast", "value": 6},
 *                     {"label": "Complication (Plugin)", "value": 7},
 *                 ]
 *
 * @enum {integer}
 */
export const WidgetId = Object.freeze({
    Weather: 0,
    Date: 1,
    Time: 2,
    Stepcount: 3,
    Battery: 4,
    Heartrate: 5,
    WeatherForecast: 6,
    Complication: 7,
})

const ROUND_PLATFORMS = ['chalk', 'gabbro'];

export function getClaySettings() {
    return new Settings(
        loadSettingsFromPersistence(),
        isRoundWatch()
    )
}

/**
 * Checks if the connected watch has a round screen.
 * @returns {boolean} False if no watch is connected.
 */
function isRoundWatch() {
    const watch = typeof Pebble.getActiveWatchInfo === 'function' ? Pebble.getActiveWatchInfo() : null;
    return !!watch && ROUND_PLATFORMS.includes(watch.platform);
}

/**
 * Changes the default values of the config page to the ones for round watches, if one is connected.
 * @param {object[]} clayConfig - The config of Clay, which is changed.
 * @returns {void}
 */
export function applyRoundDefaults(clayConfig) {
    if (!isRoundWatch()) {
        return;
    }
    clayConfig.forEach(item => {
        if (item.items) {
            applyRoundDefaults(item.items);
        } else if ('roundDefaultValue' in item) {
            item.defaultValue = item.roundDefaultValue;
        }
    });
}

/**
 * Returns the widgets of all rows of the configured layout, from top to bottom.
 * @param {Settings} claySettings - The result of getClaySettings().
 * @returns {number[]} The ids of the widgets, see WidgetId.
 */
export function getActiveWidgets(claySettings) {
    const rows = [
        claySettings.Row0Widget,
        claySettings.Row1Widget,
        claySettings.Row2Widget,
        claySettings.Row3Widget,
        claySettings.Row4Widget
    ];
    if (claySettings.LayoutRowCount > 5) rows.push(claySettings.Row5Widget);
    if (claySettings.LayoutRowCount > 6) rows.push(claySettings.Row6Widget);
    return rows.map(widget => parseInt(widget, 10)).filter(widget => !isNaN(widget));
}

// Only used by the phone. The names of readings are long, all settings together wouldn't fit into a message.
const PHONE_ONLY_SETTINGS = /^(Row\dComplication(Entry)?|ClearWeatherCache)$/;

/**
 * Removes the settings that the watch doesn't know.
 * @param {object} settings - All settings by message key.
 * @returns {object} A copy with the settings for the watch.
 */
export function withoutPhoneOnlySettings(settings) {
    const watchSettings = {};
    Object.keys(settings)
        .filter(key => !PHONE_ONLY_SETTINGS.test(key))
        .forEach(key => {
            watchSettings[key] = settings[key];
        });
    return watchSettings;
}

/**
 * Loads the raw dictionary data from the persistence.
 * Use getClaySettings() to get a wrapper object that exposes all available settings.
 *
 * @returns {{}|any|{}}
 */
function loadSettingsFromPersistence() {
    try {
        return Persistence.getJson(StorageKeys.CLAY_SETTINGS_KEY) || {};
    } catch (e) {
        logger.error('Could not load the stored settings, using the defaults: ' + e);
        return {};
    }
}

/**
 * Checks whether the last save of the config page asked for clearing the weather data, and resets that request.
 * Clay stores it like any other setting, so without the reset every later save would clear the weather data again.
 * All other stored settings are left untouched.
 *
 * @returns {boolean} True if the weather data should be cleared.
 */
export function consumeClearWeatherCacheRequest() {
    const storedSettings = loadSettingsFromPersistence();
    if (!storedSettings.ClearWeatherCache) {
        return false;
    }
    storedSettings.ClearWeatherCache = false;
    Persistence.putJson(StorageKeys.CLAY_SETTINGS_KEY, storedSettings);
    return true;
}

export function isWeatherSimulationEnabled() {
    return !!getClaySettings().WeatherUseSimulation;
}
