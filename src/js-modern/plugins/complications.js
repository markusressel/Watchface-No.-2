import {logger} from '../logger.js';
import * as config from '../config/config';
import {WidgetId} from '../config/config';
import {sendDictToWatch} from '../app_messaging';
import {toDotText} from './dot_text';
import {parseReading} from './reading_options';

// Shows data of the plugins of the Pebble app in the "Complication" rows. A row shows the reading selected in the settings.
// The automatic rows share the user's preferred readings: the first one shows the first reading that has a value, the
// second one the next, and so on.
// See https://developer.repebble.com/guides/plugins/preview/

// Some plugins update every few seconds, but every message costs battery
const MIN_SEND_INTERVAL_MS = 10 * 1000;
const RETRY_DELAY_MS = 60 * 1000;

// The reading can't be shown at all. After other errors, like a timeout, the last value stays.
const PERMANENT_ERRORS = ['PERMISSION_DENIED', 'PLUGIN_UNAVAILABLE', 'INVALID_REQUEST'];

/**
 * @typedef {object} Reading
 * @property {string} category
 * @property {string} item
 * @property {number} index - Which instance of the item, e.g. the first of several weather locations.
 * @property {string} property
 * @property {string|null|undefined} text - Undefined until the plugin has answered, null if there is no value.
 */

let preferencesSubscription = null;
let readingSubscriptions = [];
/** @type {Reading[]} */
let preferredReadings = [];
let preferencesKey = null;
/** @type {(Reading|null)[]} The selected reading of every complication row from top to bottom, null if automatic. */
let rows = [];
let selectionSubscriptions = [];

let wantedTexts = null;
let deliveredTexts = null;
let isSending = false;
let sendTimer = null;
let nextSendTime = 0;

/**
 * Reads the preferred readings and keeps the watch up to date, if any row shows them. Has to be called again when the
 * settings have changed.
 * @returns {void}
 */
export function start() {
    stop();

    const claySettings = config.getClaySettings();
    rows = [];
    config.getActiveWidgets(claySettings).forEach((widget, row) => {
        if (widget === WidgetId.Complication) {
            rows.push(getSelectedReading(claySettings, row));
        }
    });
    if (rows.length === 0) {
        return;
    }
    if (typeof Pebble.subscribeToSource !== 'function') {
        logger.warn('This version of the Pebble app has no plugins, complications stay empty.');
        return;
    }

    selectionSubscriptions = rows.filter(reading => reading !== null).map(subscribeToReading);
    if (rows.every(reading => reading !== null)) {
        return;
    }
    preferencesSubscription = subscribe({
        category: 'preferences',
        item: 'complications',
        onData: onPreferences,
        onError: onPreferencesError
    });
}

/**
 * Sends the current texts again, because the watchface was restarted and has lost them.
 * @returns {void}
 */
export function resend() {
    deliveredTexts = null;
    nextSendTime = 0;
    clearTimeout(sendTimer);
    sendTimer = null;
    sendWhenDue();
}

function stop() {
    if (preferencesSubscription) {
        preferencesSubscription.unsubscribe();
        preferencesSubscription = null;
    }
    selectionSubscriptions.forEach(subscription => subscription.unsubscribe());
    selectionSubscriptions = [];
    unsubscribePreferredReadings();
    preferencesKey = null;
    wantedTexts = null;
}

/**
 * @param {Settings} claySettings
 * @param {number} row - The index of the row.
 * @returns {Reading|null} The reading selected for the row, null if it is automatic.
 */
function getSelectedReading(claySettings, row) {
    const reading = parseReading(claySettings['Row' + row + 'Complication']);
    return reading && {...reading, index: parseInt(claySettings['Row' + row + 'ComplicationEntry'], 10) || 0};
}

function unsubscribePreferredReadings() {
    readingSubscriptions.forEach(subscription => subscription.unsubscribe());
    readingSubscriptions = [];
    preferredReadings = [];
}

/**
 * @param {object} request - The request for Pebble.subscribeToSource().
 * @returns {{unsubscribe: function(): void}} The subscription. After unsubscribing, no callback is called anymore.
 */
function subscribe(request) {
    let isActive = true;
    const subscription = Pebble.subscribeToSource({
        ...request,
        onData: envelope => isActive && request.onData(envelope),
        onError: error => isActive && request.onError(error)
    });
    return {
        unsubscribe: () => {
            isActive = false;
            subscription.unsubscribe();
        }
    };
}

function onPreferences(envelope) {
    const newReadings = (envelope.instances || []).map(toReading).filter(reading => reading !== null);
    const key = JSON.stringify(newReadings);
    if (key === preferencesKey) {
        return;
    }
    preferencesKey = key;
    logger.info('Preferred complications: ' + key);

    unsubscribePreferredReadings();
    preferredReadings = newReadings;
    readingSubscriptions = preferredReadings.map(subscribeToReading);
    updateTexts();
}

function onPreferencesError(error) {
    logger.error('Could not read the preferred complications: ' + error.code);
    if (preferencesKey === null) {
        // Don't let the other rows wait for them
        preferencesKey = '';
        updateTexts();
    }
}

function subscribeToReading(reading) {
    return subscribe({
        category: reading.category,
        item: reading.item,
        properties: [reading.property],
        onData: data => onReadingData(reading, data),
        onError: error => onReadingError(reading, error)
    });
}

/**
 * @param {object} instance - An instance of preferences/complications.
 * @returns {Reading|null} The reading, null if it is incomplete.
 */
function toReading(instance) {
    const properties = instance.properties || {};
    const textOf = name => properties[name] && properties[name].shortText && properties[name].shortText.text;
    const index = properties.index && properties.index.numericValue ? properties.index.numericValue.value : 0;
    const reading = {category: textOf('category'), item: textOf('item'), index, property: textOf('property')};
    return reading.category && reading.item && reading.property ? reading : null;
}

function onReadingData(reading, envelope) {
    const instance = (envelope.instances || [])[reading.index];
    const shapes = instance && instance.properties && instance.properties[reading.property];
    reading.text = shapes ? toDotText(formatShapes(shapes)) || null : null;
    updateTexts();
}

function onReadingError(reading, error) {
    logger.warn('Could not read ' + reading.category + '/' + reading.item + ': ' + error.code);
    if (reading.text === undefined || PERMANENT_ERRORS.includes(error.code)) {
        reading.text = null;
    }
    updateTexts();
}

/**
 * Formats a property of a plugin, which offers the same value in one or more shapes.
 * @param {object} shapes - The shapes of the property.
 * @returns {string} The text, empty if no shape can be shown as text.
 */
export function formatShapes(shapes) {
    if (shapes.shortText && shapes.shortText.text) {
        return shapes.shortText.text;
    }
    if (shapes.numericValue && typeof shapes.numericValue.value === 'number') {
        return Math.round(shapes.numericValue.value * 10) / 10 + (shapes.numericValue.unit || '');
    }
    if (shapes.timestamp && typeof shapes.timestamp.value === 'number') {
        const date = new Date(shapes.timestamp.value * 1000);
        return date.getHours() + ':' + ('0' + date.getMinutes()).slice(-2);
    }
    if (shapes.longText && shapes.longText.text) {
        return shapes.longText.text;
    }
    if (shapes.boolean) {
        return shapes.boolean.value ? 'On' : 'Off';
    }
    return '';
}

/**
 * Returns the texts for the automatic rows. Readings without a value are skipped.
 * @param {number} count - The number of automatic rows.
 * @returns {string[]|null} The texts, or null while a plugin still has to answer. Otherwise the rows would show later
 * readings first and then change.
 */
function getAutomaticTexts(count) {
    const texts = [];
    if (count > 0 && preferencesKey === null) {
        return null;
    }
    for (const reading of preferredReadings) {
        if (texts.length === count) {
            break;
        }
        if (reading.text === undefined) {
            return null;
        }
        if (reading.text !== null) {
            texts.push(reading.text);
        }
    }
    return texts;
}

/**
 * Collects the texts of all rows and sends them, once all plugins have answered.
 * @returns {void}
 */
function updateTexts() {
    const automaticTexts = getAutomaticTexts(rows.filter(reading => reading === null).length);
    if (automaticTexts === null || rows.some(reading => reading !== null && reading.text === undefined)) {
        return;
    }
    wantedTexts = rows
        .map(reading => (reading !== null ? reading.text : automaticTexts.shift()) || '')
        .join('\n');
    sendWhenDue();
}

function sendWhenDue() {
    if (wantedTexts === null || wantedTexts === deliveredTexts || isSending || sendTimer !== null) {
        return;
    }

    const delay = nextSendTime - Date.now();
    if (delay > 0) {
        sendTimer = setTimeout(() => {
            sendTimer = null;
            sendWhenDue();
        }, delay);
        return;
    }

    const texts = wantedTexts;
    isSending = true;
    sendDictToWatch(
        {ComplicationTexts: texts},
        'Complications sent to Pebble successfully!',
        'Error sending complications to Pebble!',
        received => {
            isSending = false;
            deliveredTexts = received ? texts : null;
            nextSendTime = Date.now() + (received ? MIN_SEND_INTERVAL_MS : RETRY_DELAY_MS);
            sendWhenDue();
        }
    );
}
