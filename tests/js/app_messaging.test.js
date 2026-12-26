import {encodeDecimalAsInt, encodeNumberArray} from '../../src/js-modern/app_messaging';

describe('app_messaging.js', () => {
    test.each([
        [1.24, 0, 1],
        [1.24, 1, 12],
        [1.24, 2, 124],
        [1.2346, 3, 1235],
        [-0.5, 1, -5],
    ])('encodeDecimalAsInt(%p, %p) returns %p', (value, decimalPlaces, expected) => {
        expect(encodeDecimalAsInt(value, decimalPlaces)).toBe(expected);
    });

    test.each([[null], [undefined], ['1.2']])('encodeDecimalAsInt(%p) returns 0', value => {
        expect(encodeDecimalAsInt(value, 1)).toBe(0);
    });

    test('encodeNumberArray joins the values', () => {
        expect(encodeNumberArray([1, -2, 3])).toBe('1,-2,3');
    });
});
