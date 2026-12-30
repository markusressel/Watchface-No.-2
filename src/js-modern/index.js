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
    addReadingOptions(clay.config, config.getClaySettings());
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

// The config page sends every change while it is open, see startLiveUpdates() in custom-clay.js. Older versions of the
// Pebble app never call this.
Pebble.addEventListener('configmessage', function (e) {
    const message = e.data || {};
    if (message.type === 'hello') {
        e.respond({ok: true});
    } else if (message.type === 'settings') {
        try {
            applySettings(JSON.stringify(message.settings), true);
            e.respond({ok: true});
        } catch (error) {
            logger.error('Could not apply the change of the config page: ' + error);
            e.respond({error: String(error)});
        }
    } else {
        e.respond({error: 'Unknown message type: ' + message.type});
    }
});

/**
 * Stores the settings of the config page, sends them to the watch and refreshes what depends on them.
 * @param {string} response - The settings as JSON, serialized by Clay.
 * @param {boolean} [onlyChanges] - Whether to leave the weather and the complications alone if no setting of them has
 * changed. Otherwise every single change on the page would download the weather.
 * @returns {void}
 */
function applySettings(response, onlyChanges = false) {
    const previousSettings = config.getClaySettings().toJSON();
    // This also stores the settings in localStorage
    const settings = config.storeKeepingOthers(() => clay.getSettings(response, false));
    const settingsDictionary = Clay.prepareSettingsForAppMessage(config.withoutPhoneOnlySettings(settings));
    const clearWeather = config.consumeClearWeatherCacheRequest();
    const changedKeys = config.getChangedKeys(previousSettings, config.getClaySettings().toJSON());

    if (!onlyChanges || changedKeys.some(config.isComplicationSetting)) {
        complications.start();
    }

    const refreshWeather = !onlyChanges || changedKeys.some(config.isWeatherSetting);
    sendLatestSettingsToWatch(settingsDictionary, function () {
        if (clearWeather) {
            logger.info("ClearWeatherCache flag detected, clearing weather data.");
            weather.clearWeatherData(() => weather.getWeather());
        } else if (refreshWeather) {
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
            Persistence.putJson(StorageKeys.SETTINGS_UNDELIVERED_KEY, !received);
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
    const settingsJson = config.getClaySettings().toJSON();
    if (settingsJson) {
        sendSettingsToWatch(Clay.prepareSettingsForAppMessage(config.withoutPhoneOnlySettings(settingsJson)), onDone);
    } else {
        onDone();
    }
}

// Listen for when an AppMessage is received
Pebble.addEventListener('appmessage',
    function (e) {
        // Get the dictionary from the message
        const dict = e.payload;

        logger.info('AppMessage received: ' + JSON.stringify(dict));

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
