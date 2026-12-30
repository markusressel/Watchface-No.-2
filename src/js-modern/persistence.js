import {logger} from './logger.js';

/**
 * @enum {string}
 */
export const StorageKeys = Object.freeze({
    CLAY_SETTINGS_KEY: 'clay-settings',
    // true while the watch has not received the latest settings
    SETTINGS_UNDELIVERED_KEY: 'settings-undelivered',
    // whether the watch uses the 24-hour clock, as of its last launch
    IS_24H_CLOCK_KEY: 'is-24h-clock',
})

class Persistence {
    constructor() {
    }

    /**
     * @param key {StorageKeys}
     * @param value {object}
     */
    putJson(key, value) {
        const stringified = JSON.stringify(value);
        localStorage.setItem(key, stringified);
    }

    /**
     * @param key {StorageKeys}
     */
    getJson(key) {
        try {
            const rawValue = localStorage.getItem(key)
            return rawValue ? JSON.parse(rawValue) : null;
        } catch (e) {
            logger.error('Error retrieving JSON from localStorage:', e);
            return null;
        }
    }
}

export default new Persistence();