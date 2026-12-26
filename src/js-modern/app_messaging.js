import {logger} from './logger.js';

/**
 * Sends a dictionary to the watch and logs the result.
 * @param {object} dictionary - The message.
 * @param {string} successMessage - Logged when the watch received the message.
 * @param {string} errorMessage - Logged when sending failed.
 * @param {function(boolean): void} [onDone] - Called after the message was received (true) or failed (false). The watch
 * drops messages that arrive while it is still busy with the previous one, so use this to send several in a row.
 * @returns {void}
 */
export function sendDictToWatch(dictionary, successMessage, errorMessage, onDone = () => {}) {
    Pebble.sendAppMessage(
        dictionary,
        function (e) {
            logger.info(successMessage);
            onDone(true);
        },
        function (e) {
            logger.error(errorMessage);
            onDone(false);
        }
    );
}

/**
 * Encodes an array of numbers into a comma-separated string for transmission via Pebble's AppMessage system, which does not support arrays.
 * @param {number[]} values - The array of numbers to encode.
 * @returns {string} The encoded string.
 */
export function encodeNumberArray(values) {
    return values.join(',');
}

/**
 * Encodes a decimal number into an integer by shifting the decimal point by the given number of places and rounding.
 * This allows us to send decimal values in an integer format, which is necessary because Pebble's AppMessage system does not support floating-point numbers.
 * @param {number|null} value - The number to convert.
 * @param {number} decimalPlaces - The number of decimal places to encode.
 * @returns {number} The converted integer value, 0 if there is no value.
 */
export function encodeDecimalAsInt(value, decimalPlaces) {
    if (typeof value !== 'number') {
        return 0;
    }

    return Math.round(value * Math.pow(10, decimalPlaces));
}
