const persistenceModule = require('../../src/js-modern/persistence');
const Persistence = persistenceModule.default || persistenceModule;
const StorageKeys = persistenceModule.StorageKeys;

// Mock localStorage if it does not exist
if (typeof localStorage === 'undefined') {
    global.localStorage = {
        setItem: jest.fn(),
        getItem: jest.fn(),
        clear: jest.fn(),
    };
} else {
    // If it exists in jsdom, we can spy on it
    jest.spyOn(localStorage, 'setItem');
    jest.spyOn(localStorage, 'getItem');
}

describe('Persistence', () => {
    beforeEach(() => {
        jest.clearAllMocks();
        if (localStorage.clear) {
            localStorage.clear();
        }
    });

    describe('putJson', () => {
        test('should stringify and store the value', () => {
            const key = StorageKeys.CLAY_SETTINGS_KEY;
            const value = {a: 1, b: 'test'};
            Persistence.putJson(key, value);
            expect(localStorage.setItem).toHaveBeenCalledWith(key, JSON.stringify(value));
        });
    });

    describe('getJson', () => {
        test('should retrieve the value from localStorage', () => {
            const key = StorageKeys.CLAY_SETTINGS_KEY;
            const value = {a: 1, b: 'test'};
            // Mock the return value for this specific call
            localStorage.getItem = jest.fn().mockReturnValueOnce(JSON.stringify(value));

            const result = Persistence.getJson(key);
            expect(localStorage.getItem).toHaveBeenCalledWith(key);
            expect(result).toEqual(value);
        });

        test('should return null if value is not set', () => {
            const key = 'testKey';
            localStorage.getItem = jest.fn().mockReturnValueOnce(null);
            const result = Persistence.getJson(key);
            expect(result).toBeNull();
        });
    });
});
