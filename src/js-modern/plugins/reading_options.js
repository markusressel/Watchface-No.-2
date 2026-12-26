import {logger} from '../logger.js';

// Value of the option that shows the user's preferred readings
export const AUTOMATIC = 'auto';

const READING_SETTING = /^Row\dComplication$/;

// Shapes that formatShapes() can show as text
const TEXT_SHAPES = ['shortText', 'numericValue', 'timestamp', 'longText', 'boolean'];

// Not something to look at
const HIDDEN_CATEGORIES = ['preferences'];

// The config page is a single URL of HTML and JavaScript, in which other characters could have a special meaning
const SAFE_NAME = /^[\w .:-]+$/;

/**
 * Splits the value of an option, e.g. "phone/phone_state/battery_level".
 * @param {string} value - The value of a Row<N>Complication setting.
 * @returns {{category: string, item: string, property: string}|null} Null for the automatic selection.
 */
export function parseReading(value) {
    const [category, item, property] = String(value).split('/');
    return category && item && property ? {category, item, property} : null;
}

/**
 * Adds everything that the installed plugins offer to the options of the Row<N>Complication settings.
 * @param {object[]} clayConfig - The config of Clay, which is changed.
 * @param {object} claySettings - The current settings.
 * @returns {void}
 */
export function addReadingOptions(clayConfig, claySettings) {
    const groups = getOptionGroups();
    const values = [].concat(...groups.map(group => group.value.map(option => option.value)));

    findReadingItems(clayConfig).forEach(item => {
        const automatic = item.options.find(option => option.value === AUTOMATIC);
        const options = [automatic, ...groups];

        // Keep the selection if its plugin was removed, it may come back
        const selected = claySettings[item.messageKey];
        const reading = parseReading(selected);
        if (reading && !values.includes(selected) && isSafe(reading)) {
            options.push({label: toLabel(reading) + ' (not available)', value: selected});
        }
        item.options = options;
    });
}

function findReadingItems(items) {
    return [].concat(...items.map(item => {
        if (item.items) {
            return findReadingItems(item.items);
        }
        return READING_SETTING.test(item.messageKey) ? [item] : [];
    }));
}

function isSafe(reading) {
    return [reading.category, reading.item, reading.property].every(name => SAFE_NAME.test(name));
}

function toWords(name) {
    const words = name.replace(/_/g, ' ');
    return words.charAt(0).toUpperCase() + words.slice(1);
}

function toLabel(reading) {
    return toWords(reading.item) + ': ' + reading.property.replace(/_/g, ' ');
}

/**
 * Several plugins can offer the same reading, the user chooses one of them in the Pebble app. So the options are grouped
 * by category, not by plugin.
 * @returns {{label: string, value: {label: string, value: string}[]}[]} Groups of options for a select of Clay.
 */
function getOptionGroups() {
    const categories = {};
    getInstalledPlugins().forEach(plugin => (plugin.sources || []).forEach(source => {
        if (HIDDEN_CATEGORIES.includes(source.category)) {
            return;
        }
        (source.items || []).forEach(item => Object.keys(source.properties || {}).forEach(property => {
            const reading = {category: source.category, item, property};
            const hasText = source.properties[property].some(shape => TEXT_SHAPES.includes(shape));
            if (hasText && isSafe(reading)) {
                const options = categories[source.category] = categories[source.category] || {};
                options[[source.category, item, property].join('/')] = toLabel(reading);
            }
        }));
    }));
    return Object.keys(categories).sort().map(category => ({
        label: toWords(category),
        value: Object.keys(categories[category]).map(value => ({label: categories[category][value], value}))
    }));
}

function getInstalledPlugins() {
    if (typeof Pebble.enumeratePlugins !== 'function') {
        return [];
    }
    try {
        return Pebble.enumeratePlugins() || [];
    } catch (error) {
        logger.error('Could not list the plugins: ' + error);
        return [];
    }
}
