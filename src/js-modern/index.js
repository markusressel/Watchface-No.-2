import {logger} from './logger.js';
import Clay from '@rebble/clay';
import clayConfig from './generated/configPage';
import customClay from './config/custom-clay';
import * as config from './config/config';
import * as weather from './weather/weather';
import * as complications from './plugins/complications';
import {addReadingOptions} from './plugins/reading_options';
import {sendDictToWatch} from './app_messaging';
import Persistence, {StorageKeys} from './persistence';

// Clay's own event handlers don't tell when the settings have reached the watch, but we have to wait for that
// before sending weather data. So we handle the events ourselves.
const clay = new Clay(clayConfig, customClay, {autoHandleEvents: false});

Pebble.addEventListener('showConfiguration', function () {
    // Clay only reads it at launch, when the watch may not be connected yet. The page needs it for the capabilities.
    clay.meta.activeWatchInfo = config.getWatchInfo();
    config.applyPlatformDefaults(clay.config);
    config.migrateStoredSettings();
    addReadingOptions(clay.config, config.getClaySettings());
    clay.meta.userData = {is24hClock: Persistence.getJson(StorageKeys.IS_24H_CLOCK_KEY) === true};
    Pebble.openURL(clay.generateUrl());
});

// When the config page is closed, store the new settings, send them to the watch and refresh the weather, as the
// settings may affect it.
Pebble.addEventListener('webviewclosed', function (e) {
    if (!e || !e.response) {
        return;
    }

    try {
        applySettings(e.response);
    } catch (error) {
        logger.error('Could not read the settings of the config page: ' + error);
    }
});

// The config page repeats its message every 2 seconds. Timers can be late, for example while the phone is busy.
const PREVIEW_TIMEOUT_MS = 7000;
let previewTimer = null;

// The config page shows its changes on the watch while it is open, see startPreview() in custom-clay.js. Older versions
// of the Pebble app never call this.
Pebble.addEventListener('configmessage', function (e) {
    const message = e.data || {};
    try {
        if (message.type === 'preview') {
            showPreview(message.settings, message.light);
        } else if (message.type === 'endPreview') {
            endPreview();
        } else if (message.type !== 'hello') {
            throw new Error('Unknown message type: ' + message.type);
        }
        e.respond({ok: true});
    } catch (error) {
        logger.error('Could not handle the message of the config page: ' + error);
        e.respond({error: String(error)});
    }
});

/**
 * Shows settings on the watch without storing them, until endPreview() is called or the page stops repeating them.
 * @param {object|null} claySettings - The settings, serialized by Clay, or null without any changes.
 * @param {boolean} light - Whether to keep the backlight on. Otherwise it behaves like always.
 * @returns {void}
 */
function showPreview(claySettings, light) {
    if (claySettings === undefined) {
        throw new Error('The settings are missing');
    }
    const settings = claySettings && config.flattenClaySettings(claySettings);
    clearTimeout(previewTimer);
    previewTimer = setTimeout(() => {
        logger.info('The config page was closed without saving');
        endPreview();
    }, PREVIEW_TIMEOUT_MS);
    changePreview(settings);
    keepLightOn(light);
}

// The watch turns the light off after 60 seconds without a message, in case that the connection is lost
const LIGHT_REPEAT_INTERVAL_MS = 25 * 1000;
let lightTimer = null;

/**
 * Keeps the backlight of the watch on, or returns it to the normal behavior.
 * @param {boolean} on
 * @returns {void}
 */
function keepLightOn(on) {
    if (Boolean(on) === (lightTimer !== null)) {
        return;
    }
    const send = () => sendDictToWatch(
        {PreviewLight: on ? 1 : 0}, 'Backlight changed: ' + on, 'Could not change the backlight'
    );
    if (on) {
        lightTimer = setInterval(send, LIGHT_REPEAT_INTERVAL_MS);
    } else {
        clearInterval(lightTimer);
        lightTimer = null;
    }
    send();
}

/**
 * Shows the stored settings on the watch again.
 * @returns {void}
 */
function endPreview() {
    clearTimeout(previewTimer);
    keepLightOn(false);
    changePreview(null);
}

/**
 * Sends the settings of the preview, or the stored ones, and refreshes what depends on the changed settings.
 * @param {object|null} preview - The settings by message key, null for the stored ones.
 * @returns {void}
 */
function changePreview(preview) {
    const previousSettings = config.getClaySettings().toJSON();
    config.setPreview(preview);
    const changedKeys = config.getChangedKeys(previousSettings, config.getClaySettings().toJSON());
    if (changedKeys.length === 0) {
        return;
    }
    if (changedKeys.some(config.isComplicationSetting)) {
        complications.start();
    }
    const refreshWeather = changedKeys.some(config.isWeatherSetting);
    sendLatestSettingsToWatch(createSettingsMessage(), () => {
        if (refreshWeather) {
            weather.getWeather();
        }
    });
}

/**
 * Creates the message with the current settings. The watch doesn't store the ones of a preview.
 * @returns {object}
 */
function createSettingsMessage() {
    const message = Clay.prepareSettingsForAppMessage(
        config.withoutPhoneOnlySettings(config.getClaySettings().toJSON())
    );
    return config.isPreview() ? {...message, SettingsPreview: 1} : message;
}

/**
 * Stores the settings of the config page, sends them to the watch and refreshes what depends on them.
 * @param {string} response - The settings as JSON, serialized by Clay.
 * @returns {void}
 */
function applySettings(response) {
    // This also stores the settings in localStorage
    const settings = config.storeKeepingOthers(() => clay.getSettings(response, false));
    const settingsDictionary = Clay.prepareSettingsForAppMessage(config.withoutPhoneOnlySettings(settings));
    clearTimeout(previewTimer);
    keepLightOn(false);
    config.setPreview(null);

    complications.start();

    const clearWeather = config.consumeClearWeatherCacheRequest();

    sendLatestSettingsToWatch(settingsDictionary, function () {
        if (clearWeather) {
            logger.info("ClearWeatherCache flag detected, clearing weather data.");
            weather.clearWeatherData(() => weather.getWeather());
        } else {
            weather.getWeather();
        }
    });
}

// The settings that wait until the watch has received the previous ones
let nextSettings = null;

/**
 * Sends settings to the watch. While it is still busy with earlier ones, only the latest settings are kept for later:
 * changes on the config page can come faster than the watch receives them.
 * @param {object} settingsDictionary - The message with the settings.
 * @param {function(): void} onDone - Called after the message, or a later one that replaced it, was received or failed.
 * @returns {void}
 */
function sendLatestSettingsToWatch(settingsDictionary, onDone) {
    if (isSendingSettings) {
        const callbacks = nextSettings ? nextSettings.callbacks : [];
        nextSettings = {settingsDictionary, callbacks: callbacks.concat(onDone)};
        return;
    }
    sendSettingsToWatch(settingsDictionary, onDone);
}

// Whether settings have been sent since the launch, so the ones of an earlier launch don't have to be sent again
let hasSentSettings = false;
let isSendingSettings = false;

/**
 * Sends settings to the watch, and remembers whether it received them. If not, they are sent again at the next launch.
 * @param {object} settingsDictionary - The message with the settings.
 * @param {function(): void} [onDone] - Called after the message was received or failed.
 * @returns {void}
 */
function sendSettingsToWatch(settingsDictionary, onDone = () => {}) {
    hasSentSettings = true;
    isSendingSettings = true;
    Persistence.putJson(StorageKeys.SETTINGS_UNDELIVERED_KEY, true);
    sendDictToWatch(
        settingsDictionary,
        'Settings sent to Pebble successfully!',
        'Error sending settings to Pebble!',
        function (received) {
            isSendingSettings = false;
            // The watch may still show a preview at the next launch, if the phone couldn't end it
            Persistence.putJson(
                StorageKeys.SETTINGS_UNDELIVERED_KEY, !received || 'SettingsPreview' in settingsDictionary
            );
            onDone();
            if (nextSettings) {
                const {settingsDictionary: latestSettings, callbacks} = nextSettings;
                nextSettings = null;
                sendSettingsToWatch(latestSettings, () => callbacks.forEach(callback => callback()));
            }
        }
    );
}

// Listen for when the watchface is opened
Pebble.addEventListener('ready',
    function (e) {
        logger.info("PebbleKit JS ready!");

        // ==========================================
        // TEMPORARY RESET CODE
        // ==========================================
        // logger.info("Wiping Clay settings...");
        // localStorage.clear();

        sendPhoneReady();
        complications.start();
    }
);

const PHONE_READY_ATTEMPTS = 5;
const PHONE_READY_RETRY_DELAY_MS = 2000;

/**
 * Tells the watch that messages are received from now on. Requests that the watch sent earlier are lost, so it repeats
 * those that were not answered yet.
 * @param {number} [attemptsLeft] - How often to try, as the watch may be busy.
 * @returns {void}
 */
function sendPhoneReady(attemptsLeft = PHONE_READY_ATTEMPTS) {
    sendDictToWatch(
        {PhoneReady: 1},
        'The watch knows that the phone is ready',
        'The watch did not receive PhoneReady, attempts left: ' + (attemptsLeft - 1),
        function (received) {
            if (!received) {
                if (attemptsLeft > 1) {
                    setTimeout(() => sendPhoneReady(attemptsLeft - 1), PHONE_READY_RETRY_DELAY_MS);
                }
            } else if (!hasSentSettings && Persistence.getJson(StorageKeys.SETTINGS_UNDELIVERED_KEY)) {
                logger.info('The watch did not receive the latest settings, sending them again');
                sendAllSettings();
            }
        }
    );
}

/**
 * Sends all settings to the watch, unless they are already on the way: the watch may repeat its request at launch.
 * @param {function(): void} [onDone] - Called after the message was received or failed.
 * @returns {void}
 */
function sendAllSettings(onDone = () => {}) {
    if (isSendingSettings) {
        logger.info('The settings are already being sent.');
        onDone();
        return;
    }
    sendSettingsToWatch(createSettingsMessage(), onDone);
}

// Listen for when an AppMessage is received
Pebble.addEventListener('appmessage',
    function (e) {
        // Get the dictionary from the message
        const dict = e.payload;

        logger.info('AppMessage received: ' + JSON.stringify(dict));

        if ("Is24hClock" in dict) {
            Persistence.putJson(StorageKeys.IS_24H_CLOCK_KEY, dict.Is24hClock === 1);
        }
        if ("AppReady" in dict) {
            onAppReady();
        }
        // The settings first, as they may affect the weather widgets
        const answerWeather = "RequestWeatherData" in dict ? onRequestWeatherData : () => {};
        if ("RequestSettings" in dict) {
            sendAllSettings(answerWeather);
        } else {
            answerWeather();
        }
    }
);

function onAppReady() {
    logger.info("Watchface is ready!");
    complications.resend();
}

function onRequestWeatherData() {
    weather.answerWeatherRequest();
}
