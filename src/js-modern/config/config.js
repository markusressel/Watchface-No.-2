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
 *                     {"label": "Steps, Heartrate during Activity", "value": 8},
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
    StepsOrHeartrate: 8,
})

// The settings that the watch shows while the config page is open, by message key. Never stored.
let previewSettings = null;

/**
 * Returns the current settings: the stored ones, with the changes of the preview if there is one.
 * @returns {Settings}
 */
export function getClaySettings() {
    return new Settings(
        {...loadSettingsFromPersistence(), ...previewSettings},
        getWatchInfo().platform
    )
}

/**
 * Starts, changes or ends the preview.
 * @param {object|null} settings - The settings by message key, null to use the stored ones again.
 * @returns {void}
 */
export function setPreview(settings) {
    previewSettings = settings;
}

/**
 * @returns {boolean} Whether the current settings are a preview.
 */
export function isPreview() {
    return previewSettings !== null;
}

/**
 * Converts the settings of the config page to the format in which they are stored.
 * @param {object} claySettings - The settings, serialized by Clay: {key: {value: ...}}.
 * @returns {object} The values by message key.
 */
export function flattenClaySettings(claySettings) {
    const settings = {};
    Object.keys(claySettings).forEach(key => {
        settings[key] = claySettings[key].value;
    });
    return settings;
}

/**
 * Returns the platform and the firmware of the connected watch.
 * @returns {{platform: string, firmware: {major: number, minor: number}}} The platform is "unknown" without a watch.
 */
export function getWatchInfo() {
    const watch = typeof Pebble.getActiveWatchInfo === 'function' ? Pebble.getActiveWatchInfo() : null;
    return watch || {platform: 'unknown', firmware: {major: 0, minor: 0}};
}

/**
 * Changes the default values of the config page to the ones for the connected watch.
 * @param {object[]} clayConfig - The config of Clay, which is changed.
 * @returns {void}
 */
export function applyPlatformDefaults(clayConfig) {
    const {platform} = getWatchInfo();
    clayConfig.forEach(item => {
        if (item.items) {
            applyPlatformDefaults(item.items);
        } else if (item.platformDefaultValues && platform in item.platformDefaultValues) {
            item.defaultValue = item.platformDefaultValues[platform];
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
 * Returns the settings that differ.
 * @param {object} previousSettings - All settings by message key.
 * @param {object} settings - All settings by message key.
 * @returns {string[]} The message keys.
 */
export function getChangedKeys(previousSettings, settings) {
    return Object.keys(settings).filter(key => String(settings[key]) !== String(previousSettings[key]));
}

/**
 * Tells whether the phone has to subscribe to other readings when the setting changes.
 * @param {string} key - The message key.
 * @returns {boolean}
 */
export function isComplicationSetting(key) {
    return /^(Row\d|LayoutRowCount$)/.test(key);
}

/**
 * Tells whether the weather sent to the watch depends on the setting. The watch requests missing weather itself when a
 * row starts to show it.
 * @param {string} key - The message key.
 * @returns {boolean}
 */
export function isWeatherSetting(key) {
    return ['WeatherUseSimulation', 'WeatherUseApparentTemp', 'SliderWeatherForecastPreviewHoursCount'].includes(key);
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
 * Converts stored settings of older versions, which the config page can't show.
 * @returns {void}
 */
export function migrateStoredSettings() {
    const settings = loadSettingsFromPersistence();
    // It was a toggle, now it is a select with the same values for on and off
    if (typeof settings.ShowSeconds === 'boolean') {
        settings.ShowSeconds = settings.ShowSeconds ? '1' : '0';
        Persistence.putJson(StorageKeys.CLAY_SETTINGS_KEY, settings);
    }
}

/**
 * Stores the settings of the config page. It only contains the settings that the connected watch has, so all others keep
 * their stored value, for example the forecast colors while a black and white watch is connected.
 * @param {function(): object} storeSettings - Stores the settings of the page, without all others.
 * @returns {object} The result of storeSettings.
 */
export function storeKeepingOthers(storeSettings) {
    const previousSettings = loadSettingsFromPersistence();
    const result = storeSettings();
    const settings = loadSettingsFromPersistence();
    // Without settings of older versions, which don't exist anymore
    Object.keys(new Settings({}).toJSON())
        .filter(key => key in previousSettings && !(key in settings))
        .forEach(key => {
            settings[key] = previousSettings[key];
        });
    Persistence.putJson(StorageKeys.CLAY_SETTINGS_KEY, settings);
    return result;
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
