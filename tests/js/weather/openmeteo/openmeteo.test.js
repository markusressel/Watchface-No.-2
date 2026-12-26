const mockData = require('./mock/minutely_15.json');

// Mock XMLHttpRequest
const mockOpen = jest.fn();
const mockSend = jest.fn(function () {
    this.status = 200;
    this.responseText = JSON.stringify(mockData);
    if (this.onload) {
        this.onload();
    }
});

const mockXMLHttpRequest = jest.fn(() => ({
    onload: null,
    onerror: null,
    open: mockOpen,
    send: mockSend,
}));
global.XMLHttpRequest = mockXMLHttpRequest;

const openmeteo = require('../../../../src/js-modern/weather/openmeteo/openmeteo');

describe('openmeteo.js', () => {
    beforeEach(() => {
        jest.clearAllMocks();
    });

    test('fetchWeatherData makes a GET request to the correct URL', async () => {
        const latitude = 12.34;
        const longitude = 56.78;
        const forecastHours = 6;
        const expectedUrl = `https://api.open-meteo.com/v1/forecast?latitude=${latitude}&longitude=${longitude}&minutely_15=temperature_2m,apparent_temperature,precipitation&models=best_match&forecast_days=1&forecast_minutely_15=${4 * forecastHours}&timeformat=unixtime`;

        await openmeteo.fetchWeatherData(latitude, longitude, forecastHours);

        expect(mockXMLHttpRequest).toHaveBeenCalledTimes(1);
        expect(mockOpen).toHaveBeenCalledWith('GET', expectedUrl);
        expect(mockSend).toHaveBeenCalledTimes(1);
    });

    test('fetchWeatherData returns parsed JSON on success', async () => {
        const latitude = 12.34;
        const longitude = 56.78;

        const result = await openmeteo.fetchWeatherData(latitude, longitude);

        expect(result).toEqual(mockData);
    });

    test('fetchWeatherData rejects with an error on network error', async () => {
        mockSend.mockImplementationOnce(function () {
            if (this.onerror) {
                this.onerror();
            }
        });

        const latitude = 12.34;
        const longitude = 56.78;

        await expect(openmeteo.fetchWeatherData(latitude, longitude)).rejects.toThrow('Network error');
    });

    test.each([[400], [429], [500], [503]])('fetchWeatherData rejects on HTTP status %p', async status => {
        mockSend.mockImplementationOnce(function () {
            this.status = status;
            this.responseText = '{"error": true, "reason": "some reason"}';
            this.onload();
        });

        await expect(openmeteo.fetchWeatherData(12.34, 56.78, 6)).rejects.toThrow('HTTP status ' + status);
    });

    test('fetchWeatherData rejects when the request times out', async () => {
        let timeout = null;
        mockSend.mockImplementationOnce(function () {
            timeout = this.timeout;
            this.ontimeout();
        });

        await expect(openmeteo.fetchWeatherData(12.34, 56.78, 6)).rejects.toThrow('Request timed out');
        expect(timeout).toBeGreaterThan(0);
    });
});
