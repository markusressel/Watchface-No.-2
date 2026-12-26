// The watch draws text with its own dot font, see src/c/ui/graphics/pixel_matrix_drawer.c. Its lowercase letters are
// incomplete, so everything is converted to uppercase.
const UNSUPPORTED_CHARACTERS = /[^A-Z0-9 .,:|\-/%*+'!?()$&]/g;

// Longest text of a row, see MAX_TEXT_LENGTH in src/c/ui/layer/complication.c
const MAX_TEXT_LENGTH = 24;

/**
 * Converts text to the characters that the dot font of the watch can draw. All others are left out.
 * @param {string} text - Any text.
 * @returns {string} The text for the watch, empty if nothing of it can be drawn.
 */
export function toDotText(text) {
    return String(text)
        .replace(/°/g, '*') // The font draws a degree sign for it
        .replace(/€/g, 'EUR')
        .replace(/[\u2010-\u2015\u2212]/g, '-')
        .replace(/[\u2018\u2019]/g, "'")
        .replace(/\s+/g, ' ')
        .normalize('NFD') // Splits accents from their letters, so only the accents are left out
        .toUpperCase()
        .replace(UNSUPPORTED_CHARACTERS, '')
        .replace(/ +/g, ' ')
        .trim()
        .slice(0, MAX_TEXT_LENGTH)
        .trim();
}
