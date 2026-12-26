import {logger} from './logger.js';
import Clay from '@rebble/clay';
import clayConfig from './generated/configPage';
import customClay from './config/custom-clay';
import * as config from './config/config';
import * as weather from './weather/weather';
import {sendDictToWatch} from './app_messaging';

// Clay's own event handlers don't tell when the settings have reached the watch, but we have to wait for that
// before sending weather data. So we handle the events ourselves.
const clay = new Clay(clayConfig, customClay, {autoHandleEvents: false});

Pebble.addEventListener('showConfiguration', function () {
    Pebble.openURL(clay.generateUrl());
});

// When the config page is closed, store the new settings, send them to the watch and refresh the weather, as the
// settings may affect it.
Pebble.addEventListener('webviewclosed', function (e) {
    if (!e || !e.response) {
        return;
    }

    let settingsDictionary;
    try {
        // This also stores the settings in localStorage
        settingsDictionary = clay.getSettings(e.response);
    } catch (error) {
        logger.error('Could not read the settings of the config page: ' + error);
        return;
    }

    const clearWeather = config.consumeClearWeatherCacheRequest();

    sendDictToWatch(
        settingsDictionary,
        'Settings sent to Pebble successfully!',
        'Error sending settings to Pebble!',
        function () {
            if (clearWeather) {
                logger.info("ClearWeatherCache flag detected, clearing weather data.");
                weather.clearWeatherData(() => weather.getWeather());
            } else {
                weather.getWeather();
            }
        }
    );
});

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
    Pebble.sendAppMessage({PhoneReady: 1}, () => {}, () => {
        logger.error('The watch did not receive PhoneReady, attempts left: ' + (attemptsLeft - 1));
        if (attemptsLeft > 1) {
            setTimeout(() => sendPhoneReady(attemptsLeft - 1), PHONE_READY_RETRY_DELAY_MS);
        }
    });
}

function sendAllSettings() {
    const settings = config.getClaySettings()
    const settingsJson = settings.toJSON();
    if (settingsJson) {
        const dict = Clay.prepareSettingsForAppMessage(settingsJson);
        Pebble.sendAppMessage(dict);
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
        if ("RequestWeatherData" in dict) {
            onRequestWeatherData()
        }
        if ("RequestSettings" in dict) {
            onRequestSettings()
        }
    }
);

function onAppReady() {
    logger.info("Watchface is ready!");
}

function onRequestWeatherData() {
    weather.getWeather();
}

function onRequestSettings() {
    sendAllSettings();
}
