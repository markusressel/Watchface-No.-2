// Mock Pebble
const mockPebble = {
    sendAppMessage: jest.fn((dictionary, successCallback, errorCallback) => {
        mockPebble.lastSentMessage = dictionary;
        if (successCallback) {
            successCallback();
        }
    })
};

// Mock navigator.geolocation
const mockGeolocation = {
    getCurrentPosition: jest.fn((success, error, options) => {
        success({
            coords: {
                latitude: 12.34,
                longitude: 56.78
            }
        });
    })
};

// Set up globals for weather.js
global.Pebble = mockPebble;
global.navigator = {geolocation: mockGeolocation};

// Mock the config module
const mockConfig = {
    isWeatherSimulationEnabled: jest.fn(() => false),
    getClaySettings: jest.fn(() => ({
        Row0Widget: "0", // Weather
        Row1Widget: "1", // Date
        Row2Widget: "2", // Time
        Row3Widget: "3", // Stepcount
        Row4Widget: "4", // Battery
        LayoutRowCount: 5,
        SliderWeatherForecastPreviewHoursCount: 6,
        WeatherUseApparentTemp: true,
    })),
};
jest.mock('../../../src/js-modern/config/config', () => ({
    __esModule: true,
    ...mockConfig,
    getActiveWidgets: jest.requireActual('../../../src/js-modern/config/config').getActiveWidgets,
    WidgetId: {
        Weather: 0,
        Date: 1,
        Time: 2,
        Stepcount: 3,
        Battery: 4,
        Heartrate: 5,
        WeatherForecast: 6,
    }
}));

// Mock the app_messaging module
const mockAppMessaging = {
    sendDictToWatch: jest.fn((dictionary, successMessage, errorMessage) => {
        mockPebble.sendAppMessage(dictionary, () => console.log(successMessage), () => console.log(errorMessage));
    }),
    encodeDecimalAsInt: jest.fn((value, decimalPlaces) => {
        if (typeof value !== 'number') {
            return 0;
        }
        return Math.round(value * (Math.pow(10, decimalPlaces)));
    }),
    encodeNumberArray: jest.fn(values => Array.isArray(values) ? values.join(',') : '')
};
jest.mock('../../../src/js-modern/app_messaging', () => ({
    __esModule: true,
    ...mockAppMessaging,
}));

// Mock OpenMeteo module
const mockOpenMeteo = {
    fetchWeatherData: jest.fn().mockResolvedValue({
        "minutely_15": {
            "time": ["2023-03-15T12:00:00Z", "2023-03-15T13:00:00Z"],
            "temperature_2m": [7, 8],
            "precipitation": [0.5, 1.2]
        },
        "utc_offset_seconds": 3600
    })
};
jest.mock('../../../src/js-modern/weather/openmeteo/openmeteo', () => ({
    __esModule: true,
    ...mockOpenMeteo
}));

// Now require weather.js
const weather = require('../../../src/js-modern/weather/weather');
const {WeatherData} = require("../../../src/js-modern/weather/weather");

describe('weather.js', () => {
    const originalDateNow = Date.now;

    beforeEach(() => {
        // Reset all mocks before each test
        jest.clearAllMocks();
        mockPebble.lastSentMessage = null;
        mockConfig.isWeatherSimulationEnabled.mockReturnValue(false);
        Date.now = originalDateNow; // Restore Date.now
    });

    // Test processOpenMeteoPayload
    test('processOpenMeteoPayload creates the correct dictionary data', () => {
        const mockOpenMeteoData = {
            "minutely_15": {
                "time": [
                    "2023-03-15T12:00:00Z", // March 15, 2023 12:00:00 PM UTC
                    "2023-03-15T13:00:00Z", // 1:00:00 PM UTC
                    "2023-03-15T14:00:00Z", // 2:00:00 PM UTC
                    "2023-03-16T12:00:00Z"  // next day
                ],
                "temperature_2m": [7, 8, 9, 12],
                "precipitation": [0.5, 1.2, 0.1, 0.0]
            },
            "utc_offset_seconds": 3600
        };

        Date.now = jest.fn(() => 1678881600 * 1000); // Set current time (12:00:00 UTC)

        const result = weather.processOpenMeteoPayload(mockOpenMeteoData, 'test_source');

        const expectedDictionary = {
            'WEATHER_TEMPERATURE_CURRENT': 70,
            'WEATHER_TEMPERATURE_MIN': 70,
            'WEATHER_TEMPERATURE_MAX': 120,
            'WEATHER_CONDITION': '',
            'WEATHER_RAIN_NEXT_HOUR_MM_X10': 5, // 0.5 * 10
            'WEATHER_RAIN_POP_PERCENT': 0, // pop is 0 now
            'WEATHER_TEMP_FORECAST_ENCODED': '70,80,90,120',
            'WEATHER_RAIN_FORECAST_MM_X10_ENCODED': '5,12,1,0',
            'WEATHER_FORECAST_START_TS': 1678881600 // 12:00:00 PM UTC
        };

        expect(result.toDict()).toEqual(expectedDictionary);
    });

    test('processOpenMeteoPayload uses apparent temperature when WeatherUseApparentTemp is true', () => {
        const mockOpenMeteoData = {
            "minutely_15": {
                "time": [
                    "2023-03-15T12:00:00Z"
                ],
                "temperature_2m": [7],
                "apparent_temperature": [10],
                "precipitation": [0.5]
            },
            "utc_offset_seconds": 3600
        };

        Date.now = jest.fn(() => 1678881600 * 1000); // 12:00:00 UTC

        // When WeatherUseApparentTemp is false
        mockConfig.getClaySettings.mockReturnValueOnce({
            SliderWeatherForecastPreviewHoursCount: 6,
            WeatherUseApparentTemp: false
        });
        const resultNormal = weather.processOpenMeteoPayload(mockOpenMeteoData, 'test_source');
        expect(resultNormal.WEATHER_TEMPERATURE_CURRENT).toBe(70);

        // When WeatherUseApparentTemp is true
        mockConfig.getClaySettings.mockReturnValueOnce({
            SliderWeatherForecastPreviewHoursCount: 6,
            WeatherUseApparentTemp: true
        });
        const resultApparent = weather.processOpenMeteoPayload(mockOpenMeteoData, 'test_source');
        expect(resultApparent.WEATHER_TEMPERATURE_CURRENT).toBe(100);
    });

    test('processOpenMeteoPayload falls back to temperature_2m if apparent_temperature is missing', () => {
        const mockOpenMeteoData = {
            "minutely_15": {
                "time": [
                    "2023-03-15T12:00:00Z"
                ],
                "temperature_2m": [7],
                "precipitation": [0.5]
            },
            "utc_offset_seconds": 3600
        };

        Date.now = jest.fn(() => 1678881600 * 1000); // 12:00:00 UTC

        mockConfig.getClaySettings.mockReturnValueOnce({
            SliderWeatherForecastPreviewHoursCount: 6,
            WeatherUseApparentTemp: true
        });
        const result = weather.processOpenMeteoPayload(mockOpenMeteoData, 'test_source');
        expect(result.WEATHER_TEMPERATURE_CURRENT).toBe(70);
    });


    describe('processOpenMeteoPayload timestamps', () => {
        const START = 1678881600; // March 15, 2023 12:00:00 PM UTC

        const startTimestampOf = (time, utcOffsetSeconds) => weather.processOpenMeteoPayload({
            "minutely_15": {"time": time, "temperature_2m": [7], "precipitation": [0]},
            "utc_offset_seconds": utcOffsetSeconds
        }, 'test_source').WEATHER_FORECAST_START_TS;

        test.each([[0], [32400], [-18000]])('unix timestamps are UTC, whatever the offset (%p)', offset => {
            expect(startTimestampOf([START], offset)).toBe(START);
        });

        // Whatever the timezone of the machine running this is, it can't match all of these
        test.each([
            ['2023-03-15T12:00', 0],
            ['2023-03-15T21:00', 32400],
            ['2023-03-15T07:00', -18000],
        ])('%p is local to the location (offset %p), not to the phone', (time, offset) => {
            expect(startTimestampOf([time], offset)).toBe(START);
        });

        test('a time with an explicit timezone ignores the offset', () => {
            expect(startTimestampOf(['2023-03-15T12:00:00Z'], 32400)).toBe(START);
            expect(startTimestampOf(['2023-03-15T13:00:00+01:00'], 32400)).toBe(START);
        });
    });

    describe('processOpenMeteoPayload with missing values', () => {
        const START = 1678881600;
        const process = (temperatures, precipitation, extra = {}) => {
            Date.now = jest.fn(() => START * 1000);
            return weather.processOpenMeteoPayload({
                "minutely_15": {
                    "time": temperatures.map((_, i) => START + i * 900),
                    "temperature_2m": temperatures,
                    "precipitation": precipitation,
                    ...extra
                },
                "utc_offset_seconds": 0
            }, 'test_source');
        };

        test('interpolates gaps in the temperatures', () => {
            const result = process([10, null, null, 16], [0, 0, 0, 0]);
            expect(result.WEATHER_TEMP_FORECAST_ENCODED).toBe('100,120,140,160');
            expect(result.WEATHER_TEMPERATURE_MIN).toBe(100);
        });

        test('uses the next temperature if the first ones are missing', () => {
            const result = process([null, null, 16, 17], [0, 0, 0, 0]);
            expect(result.WEATHER_TEMP_FORECAST_ENCODED).toBe('160,160,160,170');
            expect(result.WEATHER_TEMPERATURE_CURRENT).toBe(160);
            expect(result.WEATHER_FORECAST_START_TS).toBe(START);
        });

        test('ends the forecast where the temperatures end', () => {
            const result = process([15, 16, null, null], [0.1, 0.2, 0.3, 0.4]);
            expect(result.WEATHER_TEMP_FORECAST_ENCODED).toBe('150,160');
            expect(result.WEATHER_RAIN_FORECAST_MM_X10_ENCODED).toBe('1,2');
        });

        test('returns null if there is no temperature at all', () => {
            expect(process([null, null], [0, 0])).toBeNull();
        });

        test('falls back to temperature_2m if all apparent temperatures are missing', () => {
            const result = process([15, 16], [0, 0], {"apparent_temperature": [null, null]});
            expect(result.WEATHER_TEMPERATURE_CURRENT).toBe(150);
        });

        test('treats missing precipitation as dry', () => {
            expect(process([15, 16], [null, 0.4]).WEATHER_RAIN_FORECAST_MM_X10_ENCODED).toBe('0,4');
            expect(process([15, 16], undefined).WEATHER_RAIN_FORECAST_MM_X10_ENCODED).toBe('0,0');
        });
    });

    test('processOpenMeteoPayload handles the bundled simulation data', () => {
        const timeline = require('../../../src/js-modern/weather/mock/timeline.json');

        const result = weather.processOpenMeteoPayload(timeline, 'simulation');

        // 2026-06-21T22:30 in Berlin (UTC+2)
        expect(result.WEATHER_FORECAST_START_TS).toBe(Date.UTC(2026, 5, 21, 20, 30) / 1000);
        expect(result.WEATHER_TEMP_FORECAST_ENCODED.split(',')).toHaveLength(24);
    });

    test('sendWeatherToWatch', () => {
        const exampleData = new WeatherData(
            7, 7, 9, 'Clouds', 0.5, 20, [7, 8, 9, 12], [5, 12, 1, 0], 1678886400
        );

        weather.sendWeatherToWatch(exampleData, "success", "error");

        expect(mockAppMessaging.sendDictToWatch).toHaveBeenCalledTimes(1);
        expect(mockAppMessaging.sendDictToWatch).toHaveBeenCalledWith(exampleData.toDict(), "success", "error", undefined);
    });

    test('sendWeatherToWatch throws error if not passed a WeatherData instance', () => {
        expect(() => weather.sendWeatherToWatch({some: 'data'}, 'success', 'error')).toThrow('sendWeatherToWatch expects a WeatherData object');
    });

    // Test getWeather with simulation enabled
    test('getWeather uses simulated data when simulation is enabled', () => {
        mockConfig.isWeatherSimulationEnabled.mockReturnValue(true);
        weather.getWeather();

        expect(mockAppMessaging.sendDictToWatch).toHaveBeenCalledTimes(1);
        expect(mockPebble.lastSentMessage).not.toBeNull();
    });

    // Test getWeather with API call (mocked OpenMeteo)
    test('getWeather fetches and sends the weather', async () => {
        // Mock Date.now() to control pickClosestEntryToNow for the API response
        Date.now = jest.fn(() => 1678886400 * 1000); // March 15, 2023 12:00:00 PM UTC

        weather.getWeather();

        // wait for promises to resolve
        await new Promise(resolve => setImmediate(resolve));

        // The expected dictionary will be based on the mocked OpenMeteo response
        const expectedDictionary = {
            'WEATHER_TEMPERATURE_CURRENT': 80,
            'WEATHER_TEMPERATURE_MIN': 70,
            'WEATHER_TEMPERATURE_MAX': 80,
            'WEATHER_CONDITION': '', // OpenMeteo mapping explicitly sets this to empty
            'WEATHER_RAIN_NEXT_HOUR_MM_X10': 12,
            'WEATHER_RAIN_POP_PERCENT': 0, // OpenMeteo mapping explicitly sets this to 0
            'WEATHER_TEMP_FORECAST_ENCODED': '70,80',
            'WEATHER_RAIN_FORECAST_MM_X10_ENCODED': '5,12',
            'WEATHER_FORECAST_START_TS': 1678881600
        };

        expect(mockGeolocation.getCurrentPosition).toHaveBeenCalledTimes(1);
        expect(mockOpenMeteo.fetchWeatherData).toHaveBeenCalledTimes(1);
        expect(mockAppMessaging.sendDictToWatch).toHaveBeenCalledTimes(1);
        expect(mockPebble.lastSentMessage).toEqual(expectedDictionary);
    });

    test('getWeather requests the location with a timeout', () => {
        weather.getWeather();

        expect(mockGeolocation.getCurrentPosition.mock.calls[0][2]).toEqual({timeout: 15000, maximumAge: 60000});
    });

    afterEach(() => {
        delete mockPebble.platform;
    });

    describe('getWeather without a location', () => {
        beforeEach(() => {
            mockGeolocation.getCurrentPosition.mockImplementationOnce((success, error) => error());
        });

        test('uses the fallback coordinates in the emulator', () => {
            mockPebble.platform = 'pypkjs';
            weather.getWeather();
            expect(mockOpenMeteo.fetchWeatherData).toHaveBeenCalledWith(52.52, 13.405, 6);
        });

        test('does not fetch the weather on a phone', () => {
            weather.getWeather();
            expect(mockOpenMeteo.fetchWeatherData).not.toHaveBeenCalled();
        });
    });

    // Test isAnyWeatherWidgetActive
    test('isAnyWeatherWidgetActive returns true if a weather widget is active', () => {
        mockConfig.getClaySettings.mockReturnValue({
            Row0Widget: "0", // Weather
            LayoutRowCount: 1,
        });
        expect(weather.isAnyWeatherWidgetActive()).toBe(true);
    });

    test('isAnyWeatherWidgetActive returns true if a weather forecast widget is active', () => {
        mockConfig.getClaySettings.mockReturnValue({
            Row0Widget: "6", // WeatherForecast
            LayoutRowCount: 1,
        });
        expect(weather.isAnyWeatherWidgetActive()).toBe(true);
    });

    test('isAnyWeatherWidgetActive returns false if no weather-related widget is active', () => {
        mockConfig.getClaySettings.mockReturnValue({
            Row0Widget: "1", // Date
            Row1Widget: "2", // Time
            LayoutRowCount: 2,
        });
        expect(weather.isAnyWeatherWidgetActive()).toBe(false);
    });

    test('isAnyWeatherWidgetActive handles all rows', () => {
        mockConfig.getClaySettings.mockReturnValue({
            Row0Widget: "1",
            Row1Widget: "2",
            Row2Widget: "3",
            Row3Widget: "4",
            Row4Widget: "5",
            Row5Widget: "6", // WeatherForecast
            Row6Widget: "1",
            LayoutRowCount: 7,
        });
        expect(weather.isAnyWeatherWidgetActive()).toBe(true);
    });

    test('isAnyWeatherWidgetActive handles undefined rows', () => {
        mockConfig.getClaySettings.mockReturnValue({
            Row0Widget: "1",
            Row1Widget: "2",
            LayoutRowCount: 2,
        });
        expect(weather.isAnyWeatherWidgetActive()).toBe(false);
    });

    test('getWeather returns early if no weather widget is active', () => {
        mockConfig.getClaySettings.mockReturnValue({
            Row0Widget: "1", // Date (no weather)
            LayoutRowCount: 1,
        });
        const spyLog = jest.spyOn(require('../../../src/js-modern/logger').logger, 'info');
        weather.getWeather();
        expect(spyLog).toHaveBeenCalledWith('No weather widgets active, skipping weather data fetch.');
        spyLog.mockRestore();
    });

    test('getWeather error callback for getCurrentPosition', () => {
        mockConfig.getClaySettings.mockReturnValue({
            Row0Widget: "0", // Weather active
            LayoutRowCount: 1,
        });
        mockGeolocation.getCurrentPosition.mockImplementationOnce((success, error, options) => {
            error({ message: 'Location error' });
        });
        mockPebble.platform = 'pypkjs';
        const spyWarnLog = jest.spyOn(require('../../../src/js-modern/logger').logger, 'warn');
        weather.getWeather();
        expect(spyWarnLog).toHaveBeenCalledWith('Error requesting location: Location error. Using fallback coordinates (Berlin).');
        spyWarnLog.mockRestore();
    });

    test('getWeather catch block for fetchWeatherData rejection', async () => {
        mockConfig.getClaySettings.mockReturnValue({
            Row0Widget: "0", // Weather active
            LayoutRowCount: 1,
        });
        mockGeolocation.getCurrentPosition.mockImplementationOnce((success, error, options) => {
            success({ coords: { latitude: 12.34, longitude: 56.78 } });
        });
        mockOpenMeteo.fetchWeatherData.mockRejectedValueOnce(new Error('Network failure'));
        const spyErrorLog = jest.spyOn(require('../../../src/js-modern/logger').logger, 'error');
        
        weather.getWeather();
        
        // Wait for promise to resolve
        await new Promise(process.nextTick);
        
        expect(spyErrorLog).toHaveBeenCalledWith('Error during API weather request or processing: Error: Network failure');
        spyErrorLog.mockRestore();
    });

    test('getWeather when navigator.geolocation is not defined', () => {
        mockConfig.getClaySettings.mockReturnValue({
            Row0Widget: "0", // Weather active
            LayoutRowCount: 1,
        });
        const originalGeolocation = global.navigator.geolocation;
        delete global.navigator.geolocation;
        
        mockPebble.platform = 'pypkjs';
        const spyWarnLog = jest.spyOn(require('../../../src/js-modern/logger').logger, 'warn');
        weather.getWeather();
        expect(spyWarnLog).toHaveBeenCalledWith('navigator.geolocation is not available. Using fallback coordinates (Berlin).');
        spyWarnLog.mockRestore();
        
        // Restore geolocation
        global.navigator.geolocation = originalGeolocation;
    });
});
