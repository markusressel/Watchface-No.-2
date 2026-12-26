import {logger} from '../../logger.js';

const REQUEST_TIMEOUT_MS = 30 * 1000;

/**
 * Fetches weather data from the OpenMeteo API.
 * @param {number} latitude - The latitude coordinate for weather data.
 * @param {number} longitude - The longitude coordinate for weather data.
 * @param {number} forecast_hours - The number of hours to forecast.
 * @returns {Promise<JSON>} A promise that resolves with the weather data.
 */
export async function fetchWeatherData(latitude, longitude, forecast_hours) {
    const baseUrl = "https://api.open-meteo.com/v1/forecast";
    const queryParams = {
        latitude: latitude,
        longitude: longitude,
        minutely_15: "temperature_2m,apparent_temperature,precipitation",
        models: "best_match",
        forecast_days: 1,
        forecast_minutely_15: 4 * forecast_hours,
        // Unix timestamps are always UTC. ISO timestamps would be local to the requested location, without an offset.
        timeformat: "unixtime"
    };
    const url = createUrl(baseUrl, queryParams);

    logger.info("Weather request URL is: " + url);

    // Send request to OpenMeteo
    const responseText = await xhrRequest(url, 'GET');
    return JSON.parse(responseText);
}


/**
 * Constructs a URL with query parameters.
 * @param {string} baseUrl - The base URL.
 * @param {object} queryParams - An object containing key-value pairs for query parameters.
 * @returns {string} The constructed URL.
 */
function createUrl(baseUrl, queryParams) {
    let url = baseUrl;
    const params = [];
    for (const key in queryParams) {
        if (queryParams.hasOwnProperty(key)) {
            params.push(`${key}=${queryParams[key]}`);
        }
    }
    if (params.length > 0) {
        url += '?' + params.join('&');
    }
    return url;
}


/**
 * Sends an HTTP request.
 * @param {string} url - The URL to request.
 * @param {string} type - The HTTP method.
 * @returns {Promise<string>} A promise that resolves with the response body, and rejects if there is no successful response.
 */
const xhrRequest = async function (url, type) {
    return new Promise((resolve, reject) => {
        const xhr = new XMLHttpRequest();
        xhr.onload = function () {
            if (xhr.status >= 200 && xhr.status < 300) {
                resolve(xhr.responseText);
            } else {
                reject(new Error("HTTP status " + xhr.status + ": " + xhr.responseText));
            }
        };
        xhr.onerror = function () {
            reject(new Error("Network error"));
        };
        xhr.ontimeout = function () {
            reject(new Error("Request timed out"));
        };
        xhr.open(type, url);
        xhr.timeout = REQUEST_TIMEOUT_MS;
        xhr.send();
    });
};
