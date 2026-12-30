/**
 * Tests saving the settings with the real Clay, from the config page's response to the messages for the watch.
 */
jest.mock('message_keys', () => new Proxy({}, {get: (_, key) => String(key) + ':'}), {virtual: true});
jest.mock('@rebble/clay', () => jest.requireActual('@rebble/clay/dist/js/index.js'));

const mockTimeline = {
    utc_offset_seconds: 0,
    minutely_15: {time: [1678881600], temperature_2m: [7], apparent_temperature: [5], precipitation: [0]}
};

const SETTINGS_KEY = 'clay-settings';
const flushPromises = () => new Promise(resolve => setImmediate(resolve));

describe('index.js webviewclosed', () => {
    let listeners;
    let store;
    let pendingMessages;
    let requestedUrls;

    beforeEach(() => {
        listeners = {};
        store = {};
        pendingMessages = [];
        requestedUrls = [];

        global.Pebble = {
            addEventListener: (event, callback) => (listeners[event] = listeners[event] || []).push(callback),
            sendAppMessage: jest.fn((message, success, failure) => pendingMessages.push({message, success, failure})),
            getAccountToken: () => '',
            getWatchToken: () => '',
            getActiveWatchInfo: () => ({platform: 'emery', firmware: {major: 4, minor: 0}}),
            openURL: jest.fn(),
        };
        global.localStorage = {
            getItem: key => key in store ? store[key] : null,
            setItem: (key, value) => {
                store[key] = String(value);
            },
            removeItem: key => {
                delete store[key];
            },
        };
        global.navigator = {
            geolocation: {getCurrentPosition: success => success({coords: {latitude: 1, longitude: 2}})}
        };
        global.XMLHttpRequest = class {
            open(method, url) {
                requestedUrls.push(url);
            }

            send() {
                this.status = 200;
                this.responseText = JSON.stringify(mockTimeline);
                this.onload();
            }
        };

        jest.resetModules();
        require('../../src/js-modern/index');
    });

    const relaunch = () => {
        listeners = {};
        jest.resetModules();
        require('../../src/js-modern/index');
    };
    const trigger = (event, e) => listeners[event].forEach(callback => callback(e));
    const save = (settings, encode = false) => {
        const response = JSON.stringify(settings);
        trigger('webviewclosed', {response: encode ? encodeURIComponent(response) : response});
    };
    const acknowledge = async (succeed = true) => {
        const {message, success, failure} = pendingMessages.shift();
        (succeed ? success : failure)({});
        await flushPromises();
        return message;
    };
    const isWeather = message => 'WEATHER_TEMPERATURE_CURRENT' in message;

    const SETTINGS = {
        Theme: {value: 'DARK'},
        LayoutRowCount: {value: 5},
        Row0Widget: {value: '0'},
        BackgroundColor: {value: 0xFF0000},
        ShowSeconds: {value: true},
        WeatherUseApparentTemp: {value: false},
        SliderWeatherForecastPreviewHoursCount: {value: 12},
        ClearWeatherCache: {value: false},
    };
    const STORED_SETTINGS = {
        Theme: 'DARK',
        LayoutRowCount: 5,
        Row0Widget: '0',
        BackgroundColor: 0xFF0000,
        ShowSeconds: true,
        WeatherUseApparentTemp: false,
        SliderWeatherForecastPreviewHoursCount: 12,
        ClearWeatherCache: false,
    };

    describe.each([['plain', false], ['URL-encoded', true]])('with a %s response', (name, encode) => {
        test('stores the settings, sends them once and refreshes the weather', async () => {
            save(SETTINGS, encode);
            await flushPromises();
            expect(JSON.parse(store[SETTINGS_KEY])).toEqual(STORED_SETTINGS);

            // one message at a time: the watch drops a message that arrives while it is busy
            expect(pendingMessages).toHaveLength(1);
            const settingsMessage = await acknowledge();
            expect(settingsMessage['Theme:0']).toBe('DARK');
            expect(settingsMessage['ShowSeconds:0']).toBe(1);

            expect(pendingMessages).toHaveLength(1);
            const weatherMessage = await acknowledge();
            expect(weatherMessage.WEATHER_TEMPERATURE_CURRENT).toBe(70);
            expect(weatherMessage.WEATHER_FORECAST_START_TS).toBe(1678881600);
            expect(requestedUrls).toHaveLength(1);
            expect(requestedUrls[0]).toContain('forecast_minutely_15=48');
            expect(pendingMessages).toHaveLength(0);
        });
    });

    test('stores the settings of the phone, but does not send them to the watch', async () => {
        save({...SETTINGS, Row0Complication: {value: 'phone/phone_state/battery_level'}, Row0ComplicationEntry: {value: '1'}});
        await flushPromises();
        expect(JSON.parse(store[SETTINGS_KEY]).Row0Complication).toBe('phone/phone_state/battery_level');
        const isPhoneOnly = key => /Complication|ClearWeatherCache/.test(key);
        expect(Object.keys(await acknowledge()).filter(isPhoneOnly)).toEqual([]);

        trigger('appmessage', {payload: {RequestSettings: 1}});
        await acknowledge(); // weather
        const message = await acknowledge();
        expect(message['Theme:0']).toBe('DARK');
        expect(Object.keys(message).filter(isPhoneOnly)).toEqual(['ComplicationTextColor:0']);
    });

    test('keeps the custom colors when a color preset is selected', async () => {
        save({...SETTINGS, Theme: {value: 'OCEAN_D'}});
        await flushPromises();
        expect(JSON.parse(store[SETTINGS_KEY]).BackgroundColor).toBe(0xFF0000);
        const message = await acknowledge();
        expect(message['Theme:0']).toBe('OCEAN_D');
        expect(message['BackgroundColor:0']).toBe(0xFF0000);
    });

    test('offers the readings of the installed plugins on the config page', () => {
        Pebble.enumeratePlugins = () => [
            {sources: [{category: 'phone', items: ['phone_state'], properties: {battery_level: ['shortText']}}]}
        ];
        trigger('ready', {});
        trigger('showConfiguration', {});
        const page = decodeURIComponent(Pebble.openURL.mock.calls[0][0]);
        expect(page.split('phone/phone_state/battery_level')).toHaveLength(8);
    });

    test('clears the weather only for the save that asked for it', async () => {
        save({...SETTINGS, ClearWeatherCache: {value: true}});
        await flushPromises();

        expect(JSON.parse(store[SETTINGS_KEY])).toEqual(STORED_SETTINGS);
        expect(pendingMessages).toHaveLength(1);
        expect(isWeather(await acknowledge())).toBe(false);

        expect(pendingMessages).toHaveLength(1);
        expect((await acknowledge()).WEATHER_FORECAST_START_TS).toBe(0);

        expect(pendingMessages).toHaveLength(1);
        expect((await acknowledge()).WEATHER_FORECAST_START_TS).toBe(1678881600);
        expect(pendingMessages).toHaveLength(0);

        save(SETTINGS);
        await flushPromises();
        await acknowledge();
        expect((await acknowledge()).WEATHER_FORECAST_START_TS).toBe(1678881600);
        expect(pendingMessages).toHaveLength(0);
    });

    describe('preview', () => {
        const send = data => {
            const respond = jest.fn();
            trigger('configmessage', {data, respond});
            expect(respond).toHaveBeenCalledTimes(1);
            return respond.mock.calls[0][0];
        };
        const preview = changes => send({type: 'preview', settings: {...SETTINGS, ...changes}});
        const theme = message => [message['Theme:0'], message.SettingsPreview];

        beforeEach(() => {
            jest.useFakeTimers({doNotFake: ['setImmediate']});
            store[SETTINGS_KEY] = JSON.stringify(STORED_SETTINGS);
        });

        afterEach(() => {
            // In all cases, only saving changes the stored settings
            expect(JSON.parse(store[SETTINGS_KEY])).toEqual(STORED_SETTINGS);
            jest.useRealTimers();
        });

        test('answers the page', () => {
            expect(send({type: 'hello'})).toEqual({ok: true});
            expect(pendingMessages).toHaveLength(0);
        });

        test('shows a change without downloading the weather, and ends on request', async () => {
            expect(preview({Theme: {value: 'LIGHT'}})).toEqual({ok: true});
            expect(theme(await acknowledge())).toEqual(['LIGHT', 1]);
            expect(store['settings-undelivered']).toBe('true');

            expect(send({type: 'endPreview'})).toEqual({ok: true});
            expect(theme(await acknowledge())).toEqual(['DARK', undefined]);
            expect(store['settings-undelivered']).toBe('false');
            jest.runAllTimers();
            expect(pendingMessages).toHaveLength(0);
            expect(requestedUrls).toHaveLength(0);
        });

        test('ends when the page is gone, but not while it repeats its message', async () => {
            preview({Theme: {value: 'LIGHT'}});
            await acknowledge();
            for (let i = 0; i < 10; i++) {
                jest.advanceTimersByTime(2000);
                preview({Theme: {value: 'LIGHT'}});
            }
            expect(pendingMessages).toHaveLength(0);
            jest.advanceTimersByTime(7000);
            expect(theme(await acknowledge())).toEqual(['DARK', undefined]);

            // The app was only in the background
            preview({Theme: {value: 'LIGHT'}});
            expect(theme(await acknowledge())).toEqual(['LIGHT', 1]);
        });

        test('only sends the latest of several fast changes', async () => {
            ['LIGHT', 'OCEAN_L', 'OCEAN_D', 'NEON_D'].forEach(value => preview({Theme: {value}}));
            expect(pendingMessages).toHaveLength(1);
            expect(theme(await acknowledge())).toEqual(['LIGHT', 1]);
            expect(pendingMessages).toHaveLength(1);
            expect(theme(await acknowledge())).toEqual(['NEON_D', 1]);
            expect(pendingMessages).toHaveLength(0);
        });

        test('saving ends the preview', async () => {
            preview({Theme: {value: 'LIGHT'}});
            await acknowledge();
            save({...SETTINGS, Theme: {value: 'LIGHT'}});
            await flushPromises();
            expect(JSON.parse(store[SETTINGS_KEY]).Theme).toBe('LIGHT');
            expect(theme(await acknowledge())).toEqual(['LIGHT', undefined]);
            expect(isWeather(await acknowledge())).toBe(true);
            jest.runAllTimers();
            expect(pendingMessages).toHaveLength(0);
            store[SETTINGS_KEY] = JSON.stringify(STORED_SETTINGS);
        });

        test('the stored settings are sent at the next launch if the phone could not end the preview', async () => {
            preview({Theme: {value: 'LIGHT'}});
            await acknowledge();
            relaunch();
            trigger('ready', {});
            await acknowledge();
            expect(theme(await acknowledge())).toEqual(['DARK', undefined]);
        });

        test('refreshes the weather for the preview and after it, if a setting of it changed', async () => {
            preview({SliderWeatherForecastPreviewHoursCount: {value: 6}});
            await acknowledge();
            await flushPromises();
            expect(requestedUrls[0]).toContain('forecast_minutely_15=24');
            expect(isWeather(await acknowledge())).toBe(true);
            send({type: 'endPreview'});
            await acknowledge();
            await flushPromises();
            expect(requestedUrls[1]).toContain('forecast_minutely_15=48');
            expect(isWeather(await acknowledge())).toBe(true);
        });

        test('keeps the light on until the page is gone', async () => {
            const light = {type: 'preview', settings: null, light: true};
            send(light);
            expect(await acknowledge()).toEqual({PreviewLight: 1});
            for (let i = 0; i < 13; i++) {
                jest.advanceTimersByTime(2000);
                send(light);
            }
            // Repeated, because the watch turns it off otherwise
            expect(await acknowledge()).toEqual({PreviewLight: 1});
            expect(pendingMessages).toHaveLength(0);
            jest.advanceTimersByTime(7000);
            expect(await acknowledge()).toEqual({PreviewLight: 0});
            jest.runAllTimers();
            expect(pendingMessages).toHaveLength(0);
        });

        test('saving turns the light off', async () => {
            send({type: 'preview', settings: null, light: true});
            await acknowledge();
            save(SETTINGS);
            expect(await acknowledge()).toEqual({PreviewLight: 0});
            await acknowledge();
            await flushPromises();
            await acknowledge();
            expect(pendingMessages).toHaveLength(0);
        });

        test('does not clear the weather', async () => {
            preview({ClearWeatherCache: {value: true}});
            await acknowledge();
            expect(pendingMessages).toHaveLength(0);
        });

        test.each([[undefined], [null], [{type: 'other'}], [{type: 'preview'}]])('rejects %p', data => {
            expect(send(data).error).toBeTruthy();
            expect(pendingMessages).toHaveLength(0);
        });
    });

    test('refreshes the weather even if the watch rejects the settings', async () => {
        save(SETTINGS);
        await flushPromises();
        await acknowledge(false);
        expect(isWeather(await acknowledge())).toBe(true);
    });

    test('sends rejected settings again at the next launch, but only once', async () => {
        save(SETTINGS);
        await flushPromises();
        await acknowledge(false);
        await acknowledge();

        relaunch();
        trigger('ready', {});
        expect((await acknowledge()).PhoneReady).toBe(1);
        expect(pendingMessages).toHaveLength(1);
        expect((await acknowledge())['Theme:0']).toBe('DARK');

        relaunch();
        trigger('ready', {});
        expect((await acknowledge()).PhoneReady).toBe(1);
        expect(pendingMessages).toHaveLength(0);
    });

    test('sends the settings once if the watch requests them during the launch', async () => {
        store[SETTINGS_KEY] = JSON.stringify(STORED_SETTINGS);
        store['settings-undelivered'] = 'true';
        trigger('ready', {});
        trigger('appmessage', {payload: {RequestSettings: 1}});
        trigger('appmessage', {payload: {RequestSettings: 1}});
        expect(pendingMessages).toHaveLength(1);
        expect((await acknowledge()).PhoneReady).toBe(1);
        expect(pendingMessages).toHaveLength(1);
        expect((await acknowledge())['Theme:0']).toBe('DARK');
        expect(pendingMessages).toHaveLength(0);
    });

    test('fetches the weather once if the watch repeats the request', async () => {
        store[SETTINGS_KEY] = JSON.stringify(STORED_SETTINGS);
        trigger('appmessage', {payload: {RequestWeatherData: 1}});
        trigger('appmessage', {payload: {RequestWeatherData: 1}});
        await flushPromises();
        expect(requestedUrls).toHaveLength(1);
        expect(isWeather(await acknowledge())).toBe(true);

        trigger('appmessage', {payload: {RequestWeatherData: 1}});
        await flushPromises();
        expect(requestedUrls).toHaveLength(2);
    });

    test('answers a request for settings and weather one after the other', async () => {
        store[SETTINGS_KEY] = JSON.stringify(STORED_SETTINGS);
        trigger('appmessage', {payload: {RequestSettings: 1, RequestWeatherData: 1}});
        await flushPromises();
        expect(pendingMessages).toHaveLength(1);
        expect((await acknowledge())['Theme:0']).toBe('DARK');
        expect(pendingMessages).toHaveLength(1);
        expect(isWeather(await acknowledge())).toBe(true);
    });

    test('fetches the weather again if the watch rejects it, but not forever', async () => {
        jest.useFakeTimers({doNotFake: ['setImmediate']});
        store[SETTINGS_KEY] = JSON.stringify(STORED_SETTINGS);
        trigger('appmessage', {payload: {RequestWeatherData: 1}});
        for (let i = 0; i < 3; i++) {
            await flushPromises();
            expect(pendingMessages).toHaveLength(1);
            await acknowledge(false);
            jest.runAllTimers();
        }
        await flushPromises();
        expect(pendingMessages).toHaveLength(0);
        jest.useRealTimers();
    });

    test('fetches the weather again if the location is not available', async () => {
        jest.useFakeTimers({doNotFake: ['setImmediate']});
        store[SETTINGS_KEY] = JSON.stringify(STORED_SETTINGS);
        const locate = navigator.geolocation.getCurrentPosition;
        navigator.geolocation.getCurrentPosition = (success, failure) => failure({message: 'timeout'});
        trigger('appmessage', {payload: {RequestWeatherData: 1}});
        navigator.geolocation.getCurrentPosition = locate;
        jest.runAllTimers();
        await flushPromises();
        expect(isWeather(await acknowledge())).toBe(true);
        jest.useRealTimers();
    });

    test.each([[undefined], [''], ['CANCELLED'], ['%7Bbroken']])('ignores the response %p', async response => {
        store[SETTINGS_KEY] = '{"Theme":"DARK"}';

        expect(() => trigger('webviewclosed', {response})).not.toThrow();
        await flushPromises();

        expect(store[SETTINGS_KEY]).toBe('{"Theme":"DARK"}');
        expect(pendingMessages).toHaveLength(0);
    });

    test('converts the seconds toggle of older versions before the config page opens', () => {
        [[true, '1'], [false, '0'], ['2', '2']].forEach(([stored, expected]) => {
            localStorage.setItem('clay-settings', JSON.stringify({ShowSeconds: stored, ShowYear: true}));
            trigger('showConfiguration', {});
            expect(JSON.parse(localStorage.getItem('clay-settings'))).toEqual({ShowSeconds: expected, ShowYear: true});
        });
    });

    test('opens the config page with the watch info', () => {
        trigger('ready', {});
        trigger('showConfiguration', {});

        expect(Pebble.openURL).toHaveBeenCalledTimes(1);
        expect(decodeURIComponent(Pebble.openURL.mock.calls[0][0])).toContain('platform:"emery"');
    });

    test('opens the config page if the watch connected after the launch', () => {
        const watch = Pebble.getActiveWatchInfo();
        Pebble.getActiveWatchInfo = () => null;
        trigger('ready', {});
        Pebble.getActiveWatchInfo = () => watch;
        trigger('showConfiguration', {});

        expect(decodeURIComponent(Pebble.openURL.mock.calls[0][0])).toContain('platform:"emery"');
    });

    test.each([[1, 'true'], [0, 'false']])('tells the config page about the clock of the watch: %p', (value, expected) => {
        trigger('appmessage', {payload: {AppReady: 1, Is24hClock: value}});
        trigger('showConfiguration', {});
        expect(decodeURIComponent(Pebble.openURL.mock.calls[0][0])).toContain('is24hClock:' + expected);
    });

    test('opens the config page without a watch', () => {
        Pebble.getActiveWatchInfo = () => null;
        trigger('ready', {});
        trigger('showConfiguration', {});

        // Clay can't evaluate the capabilities of an item without a platform, and stops building the page
        expect(decodeURIComponent(Pebble.openURL.mock.calls[0][0])).toContain('platform:"unknown"');
    });

    test('keeps the stored settings that the page of this watch does not have', () => {
        store[SETTINGS_KEY] = JSON.stringify({ForecastTempColor0: 255, ShowYear: true, SettingOfAnOldVersion: 1});
        save({ShowYear: {value: false}});

        expect(JSON.parse(store[SETTINGS_KEY])).toEqual({ForecastTempColor0: 255, ShowYear: false});
    });

    describe('default values', () => {
        const requestSettings = platform => {
            global.Pebble.getActiveWatchInfo = () => platform && {platform, firmware: {major: 4, minor: 0}};
            trigger('appmessage', {payload: {RequestSettings: 1}});
            return pendingMessages[pendingMessages.length - 1].message;
        };
        const row5 = message => message[Object.keys(message).find(key => key.startsWith('Row4Widget'))];

        test('row 5 shows the steps on round watches, because the ring shows the battery', () => {
            expect(row5(requestSettings('gabbro'))).toBe(8);
        });

        test('row 5 shows the battery on small rectangular watches', () => {
            expect(row5(requestSettings('basalt'))).toBe(4);
        });

        test('row 6 shows the battery on the Pebble Time 2, below the steps', () => {
            const message = requestSettings('emery');
            expect(row5(message)).toBe(8);
            expect(message[Object.keys(message).find(key => key.startsWith('Row5Widget'))]).toBe(4);
        });

        test('row 5 shows the battery if the watch is unknown', () => {
            expect(row5(requestSettings(null))).toBe(4);
        });

        test.each([['emery', 130], ['basalt', 120], [null, 120]])('ratio of the time row on %s', (platform, ratio) => {
            const message = requestSettings(platform);
            const key = Object.keys(message).find(name => name.startsWith('SliderTimeRowRatioPercent'));
            expect(message[key]).toBe(ratio);
        });

        test('stored settings are kept on round watches', () => {
            store[SETTINGS_KEY] = JSON.stringify({Row4Widget: '5'});
            expect(row5(requestSettings('gabbro'))).toBe(5);
        });

        test('the config page of a round watch has the same default values', () => {
            const configPage = platform => {
                global.Pebble.getActiveWatchInfo = () => ({platform, firmware: {major: 4, minor: 0}});
                trigger('showConfiguration');
                const url = decodeURIComponent(global.Pebble.openURL.mock.calls.pop()[0]);
                return /messageKey:\s*"Row4Widget",\s*defaultValue:\s*(\d)/.exec(url)[1];
            };
            expect(configPage('basalt')).toBe('4');
            expect(configPage('gabbro')).toBe('8');
        });
    });
});
