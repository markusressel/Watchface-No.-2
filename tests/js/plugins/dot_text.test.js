import {toDotText} from '../../../src/js-modern/plugins/dot_text';

describe('toDotText', () => {
    it.each([
        ['87%', '87%'],
        ['18°C', '18*C'],
        ['Büro  Zoë', 'BURO ZOE'],
        ['Straße', 'STRASSE'],
        ['−3° – 5°', '-3* - 5*'],
        ['12,50 €', '12,50 EUR'],
        ['🎂 Party\nat Sam’s', "PARTY AT SAM'S"],
        ['日本', ''],
        ['A very long name of a calendar event', 'A VERY LONG NAME OF A CA'],
    ])('converts %j to %j', (text, expected) => {
        expect(toDotText(text)).toBe(expected);
    });
});
