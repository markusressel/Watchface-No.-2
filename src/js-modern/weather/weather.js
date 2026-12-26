import {logger} from '../logger.js';
import * as config from '../config/config';
import {WidgetId} from '../config/config';
import * as appMessaging from '../app_messaging';
import timelineSimulation from './mock/timeline.json';
import * as openmeteo from './openmeteo/openmeteo';

const GEOLOCATION_TIMEOUT_MS = 15 * 1000;
const GEOLOCATION_MAXIMUM_AGE_MS = 60 * 1000;

const FETCH_RETRIES = 2;
const FETCH_RETRY_DELAY_MS = 60 * 1000;

let retryTimer = null;
let runningFetches = 0;

export class WeatherData {

    /**
     * @param temperatureCurrent {number}
     * @param temperatureMin {number}
     * @param temperatureMax {number}
     * @param conditions {string}
     * @param rainMm {number}
     * @param popPercent {number}
     * @param temperatureForecastSeries {number[]}
     * @param rainForecastSeries {number[]}
     * @param forecastStartTimestamp {number}
     */
    constructor(
        temperatureCurrent, temperatureMin, temperatureMax, conditions,
        rainMm, popPercent,
        temperatureForecastSeries, rainForecastSeries,
        forecastStartTimestamp
    ) {
        this.WEATHER_TEMPERATURE_CURRENT = temperatureCurrent;
        this.WEATHER_TEMPERATURE_MIN = temperatureMin;
        this.WEATHER_TEMPERATURE_MAX = temperatureMax;
        this.WEATHER_CONDITION = conditions;
        this.WEATHER_RAIN_NEXT_HOUR_MM_X10 = oneDecimalToInt(rainMm);
        this.WEATHER_RAIN_POP_PERCENT = popPercent;
        this.WEATHER_TEMP_FORECAST_ENCODED = appMessaging.encodeNumberArray(temperatureForecastSeries);
        this.WEATHER_RAIN_FORECAST_MM_X10_ENCODED = appMessaging.encodeNumberArray(rainForecastSeries);
        this.WEATHER_FORECAST_START_TS = forecastStartTimestamp || 0;
    }

    toDict() {
        return {
            'WEATHER_TEMPERATURE_CURRENT': this.WEATHER_TEMPERATURE_CURRENT,
            'WEATHER_TEMPERATURE_MIN': this.WEATHER_TEMPERATURE_MIN,
            'WEATHER_TEMPERATURE_MAX': this.WEATHER_TEMPERATURE_MAX,
            'WEATHER_CONDITION': this.WEATHER_CONDITION,
            'WEATHER_RAIN_NEXT_HOUR_MM_X10': this.WEATHER_RAIN_NEXT_HOUR_MM_X10,
            'WEATHER_RAIN_POP_PERCENT': this.WEATHER_RAIN_POP_PERCENT,
            'WEATHER_TEMP_FORECAST_ENCODED': this.WEATHER_TEMP_FORECAST_ENCODED,
            'WEATHER_RAIN_FORECAST_MM_X10_ENCODED': this.WEATHER_RAIN_FORECAST_MM_X10_ENCODED,
            'WEATHER_FORECAST_START_TS': this.WEATHER_FORECAST_START_TS
        };
    }
}

export function requestSimulatedWeatherData() {
    const weatherData = processOpenMeteoPayload(
        timelineSimulation,
        'simulation/timeline.json'
    );
    sendWeatherToWatch(
        weatherData,
        'Weather data sent to Pebble successfully!',
        'Error sending weather data to Pebble!'
    );
}

/**
 * Converts a time of an Open-Meteo response to a unix timestamp.
 * @param {number|string} time - A unix timestamp (timeformat=unixtime), or an ISO 8601 string (the bundled simulation
 * data). Strings without a timezone are local to the location of the forecast.
 * @param {number} utcOffsetSeconds - The UTC offset of the location of the forecast.
 * @returns {number} The unix timestamp in seconds.
 */
function parseOpenMeteoTime(time, utcOffsetSeconds) {
    if (typeof time === 'number') {
        return time;
    }
    const hasTimezone = /(Z|[+-]\d{2}:?\d{2})$/.test(time);
    if (hasTimezone) {
        return Math.floor(Date.parse(time) / 1000);
    }
    return Math.floor(Date.parse(time + 'Z') / 1000) - utcOffsetSeconds;
}

/**
 * Fills the gaps in a series of temperatures, because the watch expects one value for every 15 minutes.
 * Gaps are interpolated, missing values at the start are set to the first known one. The series ends with the last
 * known value.
 * @param {Array<number|null>|undefined} values - The temperatures, null if missing.
 * @returns {number[]} The temperatures without gaps, empty if none is known.
 */
function fillMissingTemperatures(values) {
    const filled = [];
    let previousIndex = -1;
    (values || []).forEach((value, index) => {
        if (typeof value !== 'number') {
            return;
        }
        const previous = previousIndex >= 0 ? filled[previousIndex] : value;
        for (let i = previousIndex + 1; i < index; i++) {
            filled[i] = previous + (value - previous) * (i - previousIndex) / (index - previousIndex);
        }
        filled[index] = value;
        previousIndex = index;
    });
    return filled;
}

/**
 * Processes OpenMeteo API payload and returns WeatherData.
 * @param json {object}
 * @param sourceLabel {string}
 * @returns {WeatherData|null}
 */
export function processOpenMeteoPayload(json, sourceLabel) {
    if (!json || !json.minutely_15) {
        logger.info('No timeline data available from ' + sourceLabel + '.');
        return null;
    }

    logger.info('Weather source: ' + sourceLabel);
    logger.info('JSON response is: ' + JSON.stringify(json));

    const data = json.minutely_15;
    const times = data.time || [];
    if (times.length === 0) {
        logger.info('No timeline data available from ' + sourceLabel + '.');
        return null;
    }

    const claySettings = config.getClaySettings();
    let temperatures = [];
    if (claySettings.WeatherUseApparentTemp) {
        temperatures = fillMissingTemperatures(data.apparent_temperature);
    }
    if (temperatures.length === 0) {
        temperatures = fillMissingTemperatures(data.temperature_2m);
    }
    if (temperatures.length === 0) {
        logger.info('No temperature data available from ' + sourceLabel + '.');
        return null;
    }
    const precipitation = data.precipitation || [];

    const dts = times
        .slice(0, temperatures.length)
        .map(time => parseOpenMeteoTime(time, json.utc_offset_seconds || 0));

    const nowUtc = Math.floor(Date.now() / 1000);
    let currentIndex = 0;
    let bestDistance = Math.abs(dts[0] - nowUtc);

    for (let i = 1; i < dts.length; i++) {
        const distance = Math.abs(dts[i] - nowUtc);
        if (distance < bestDistance) {
            currentIndex = i;
            bestDistance = distance;
        }
    }

    const forecastPointCount = (parseInt(claySettings.SliderWeatherForecastPreviewHoursCount, 10) || 6) * 4;
    const limit = Math.min(dts.length, forecastPointCount);
    const forecastTemperatures = temperatures.slice(0, limit);

    const temperatureCurrent = Math.round(temperatures[currentIndex]);
    const temperatureMin = Math.round(Math.min(...forecastTemperatures));
    const temperatureMax = Math.round(Math.max(...forecastTemperatures));

    const conditions = ''; // Ignore for now
    const rainMm = precipitation[currentIndex] || 0;
    const popPercent = 0; // Not available in minutely_15

    logger.info('Current Temperature is ' + temperatureCurrent);
    logger.info('Min Temperature is ' + temperatureMin);
    logger.info('Max Temperature is ' + temperatureMax);
    logger.info('Rain from selected entry (mm/h): ' + rainMm + ', pop (%): ' + popPercent);

    const forecastStartTimestamp = dts[0];

    const temperatureForecastSeries = forecastTemperatures.map(temperature => Math.round(temperature));
    const rainForecastSeries = forecastTemperatures.map(
        (_, i) => appMessaging.encodeDecimalAsInt(precipitation[i], 1)
    );

    logger.info('Temperature forecast series: ' + temperatureForecastSeries);
    logger.info('Rain forecast series: ' + rainForecastSeries);

    return new WeatherData(
        temperatureCurrent,
        temperatureMin,
        temperatureMax,
        conditions,
        rainMm,
        popPercent,
        temperatureForecastSeries,
        rainForecastSeries,
        forecastStartTimestamp
    );
}

/**
 * Sends weather data to the watch and logs the result.
 * @param {WeatherData} weatherData
 * @param {string} successMessage
 * @param {string} errorMessage
 * @param {function(boolean): void} [onDone] - Called after the message was received (true) or failed (false).
 * @returns {void}
 */
export function sendWeatherToWatch(weatherData, successMessage, errorMessage, onDone) {
    if (!(weatherData instanceof WeatherData)) {
        throw new Error('sendWeatherToWatch expects a WeatherData object');
    }
    appMessaging.sendDictToWatch(weatherData.toDict(), successMessage, errorMessage, onDone);
}


/**
 * Fetches weather data from the selected API.
 * @param {number} latitude - The latitude coordinate for weather data.
 * @param {number} longitude - The longitude coordinate for weather data.
 * @returns {Promise<WeatherData|null>} A promise that resolves with the weather data.
 */
async function fetchWeatherData(latitude, longitude) {
    try {
        const claySettings = config.getClaySettings();
        const forecast_hours = parseInt(claySettings.SliderWeatherForecastPreviewHoursCount, 10) || 6;
        const json = await openmeteo.fetchWeatherData(latitude, longitude, forecast_hours);
        return processOpenMeteoPayload(json, 'api/openmeteo');
    } catch (error) {
        logger.error('Error during API weather request or processing: ' + error);
    }
    return null;
}

/**
 * Clears the weather data on the watch.
 * @param {function(): void} [onDone] - Called after the watch received the message, or sending it failed.
 * @returns {void}
 */
export function clearWeatherData(onDone) {
    // Send empty weather data to clear the display on the watchface
    const clearDictionary = new WeatherData(
        0,
        0,
        0,
        '',
        0,
        0,
        [],
        [],
        0
    );
    sendWeatherToWatch(
        clearDictionary,
        "Weather data cleared successfully!",
        "Error clearing weather data!",
        onDone
    );
}

export function isAnyWeatherWidgetActive() {
    const claySettings = config.getClaySettings();
    logger.info('Checking if any weather widget is active. Settings: ' + JSON.stringify(claySettings));
    const weatherWidgetTypes = [WidgetId.Weather, WidgetId.WeatherForecast]
    let activeRowTypes = [
        claySettings.Row0Widget,
        claySettings.Row1Widget,
        claySettings.Row2Widget,
        claySettings.Row3Widget,
        claySettings.Row4Widget
    ];
    if (claySettings.LayoutRowCount > 5) activeRowTypes.push(claySettings.Row5Widget);
    if (claySettings.LayoutRowCount > 6) activeRowTypes.push(claySettings.Row6Widget);

    activeRowTypes = activeRowTypes.filter(option => option !== undefined && option !== null);

    return activeRowTypes.some(option => weatherWidgetTypes.includes(parseInt(option, 10)));
}

/**
 * Fetches the weather again after a while. The watch doesn't know that something failed, and would only ask again when
 * the next update is due.
 * @param {number} retriesLeft - How often to try again.
 * @returns {void}
 */
function scheduleRetry(retriesLeft) {
    if (retriesLeft <= 0) {
        return;
    }
    clearTimeout(retryTimer);
    retryTimer = setTimeout(() => getWeather(retriesLeft - 1), FETCH_RETRY_DELAY_MS);
}

/**
 * Helper to fetch and send weather data for specified coordinates.
 * @param {number} latitude
 * @param {number} longitude
 * @param {boolean} isFallback
 * @param {number} retriesLeft - How often to try again after a failure.
 * @returns {void}
 */
function fetchAndSendWeather(latitude, longitude, isFallback, retriesLeft) {
    fetchWeatherData(latitude, longitude)
        .then(weatherData => {
            logger.info('Weather fetch process completed.');
            if (!weatherData) {
                scheduleRetry(retriesLeft);
                return;
            }
            sendWeatherToWatch(
                weatherData,
                isFallback ? 'Weather data sent to Pebble successfully (fallback location)!' : 'Weather data sent to Pebble successfully!',
                'Error sending weather data to Pebble!',
                received => {
                    if (!received) {
                        scheduleRetry(retriesLeft);
                    }
                }
            );
        })
        .catch(e => {
            logger.error((isFallback ? 'Error in weather fetch process (fallback location): ' : 'Error in weather fetch process: ') + e);
        })
        .then(() => runningFetches--);
}

/**
 * Checks if the runtime is pypkjs, which runs the JavaScript for the Pebble emulator.
 * @returns {boolean}
 */
function isRunningInEmulator() {
    return Pebble.platform === 'pypkjs';
}

/**
 * Fetches the weather for the current location and sends it to the watch, unless no widget shows it.
 * In simulation mode, the data of the bundled "timeline.json" is sent instead.
 *
 * There is no cache on the phone: the watch stores the weather itself and only asks for it when it considers its own
 * data outdated, so an answer from a cache would be just as old.
 *
 * @param {number} [retriesLeft] - How often to try again after a failure.
 * @returns {void}
 */
export function getWeather(retriesLeft = FETCH_RETRIES) {
    clearTimeout(retryTimer);

    // check if any row is set to a widget that requires weather data
    if (!isAnyWeatherWidgetActive()) {
        logger.info('No weather widgets active, skipping weather data fetch.');
        return;
    }

    if (config.isWeatherSimulationEnabled()) {
        logger.info('Simulation mode enabled. Using timeline.json weather data.');
        requestSimulatedWeatherData();
        return;
    }

    if (!navigator.geolocation) {
        if (isRunningInEmulator()) {
            runningFetches++;
            logger.warn('navigator.geolocation is not available. Using fallback coordinates (Berlin).');
            fetchAndSendWeather(52.5200, 13.4050, true, retriesLeft);
        } else {
            logger.error('navigator.geolocation is not available.');
        }
        return;
    }

    runningFetches++;
    navigator.geolocation.getCurrentPosition(
        function (pos) {
            fetchAndSendWeather(pos.coords.latitude, pos.coords.longitude, false, retriesLeft);
        },
        function (err) {
            if (isRunningInEmulator()) {
                logger.warn('Error requesting location: ' + (err ? err.message : 'unknown') + '. Using fallback coordinates (Berlin).');
                fetchAndSendWeather(52.5200, 13.4050, true, retriesLeft);
            } else {
                logger.error('Error requesting location: ' + (err ? err.message : 'unknown'));
                runningFetches--;
                scheduleRetry(retriesLeft);
            }
        },
        {timeout: GEOLOCATION_TIMEOUT_MS, maximumAge: GEOLOCATION_MAXIMUM_AGE_MS}
    );
}

/**
 * Converts a number with one decimal place (e.g. 1.2) to an integer (e.g. 12) by multiplying by 10 and rounding.
 * This allows us to send decimal values in an integer format, which is necessary because Pebble's AppMessage system does not support floating-point numbers.
 * @param {number|null} value - The number to convert.
 * @returns {number} The converted integer value.
 */
export function oneDecimalToInt(value) {
    return appMessaging.encodeDecimalAsInt(value, 1)
}

/**
 * Answers a request of the watch for the weather. The watch may repeat it while the weather is still being fetched.
 * @returns {void}
 */
export function answerWeatherRequest() {
    if (runningFetches > 0) {
        logger.info('The weather is already being fetched.');
        return;
    }
    getWeather();
}
