import {logger} from './logger.js';

/**
 * @enum {string}
 */
export const StorageKeys = Object.freeze({
    CLAY_SETTINGS_KEY: 'clay-settings',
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