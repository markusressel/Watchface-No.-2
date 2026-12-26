import {logger} from './logger.js';

// Continue with the next message if the phone app never reports a result
const RESULT_TIMEOUT_MS = 30 * 1000;

// The watch drops messages that arrive while it is still busy with the previous one, so only one is sent at a time
const queue = [];
let isSending = false;

function sendNext() {
    if (isSending || queue.length === 0) {
        return;
    }
    isSending = true;
    const {dictionary, onResult} = queue.shift();

    let isFinished = false;
    let timer = null;
    const finish = received => {
        if (isFinished) {
            return;
        }
        isFinished = true;
        clearTimeout(timer);
        isSending = false;
        try {
            onResult(received);
        } finally {
            sendNext();
        }
    };
    timer = setTimeout(() => finish(false), RESULT_TIMEOUT_MS);
    Pebble.sendAppMessage(dictionary, () => finish(true), () => finish(false));
}

/**
 * Sends a dictionary to the watch, after all earlier ones, and logs the result.
 * @param {object} dictionary - The message.
 * @param {string} successMessage - Logged when the watch received the message.
 * @param {string} errorMessage - Logged when sending failed.
 * @param {function(boolean): void} [onDone] - Called after the message was received (true) or failed (false).
 * @returns {void}
 */
export function sendDictToWatch(dictionary, successMessage, errorMessage, onDone = () => {}) {
    queue.push({
        dictionary,
        onResult: received => {
            if (received) {
                logger.info(successMessage);
            } else {
                logger.error(errorMessage);
            }
            onDone(received);
        }
    });
    sendNext();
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
