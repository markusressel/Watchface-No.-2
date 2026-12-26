const COMPLICATION = 7;

const preference = (category, item, index, property) => ({
    properties: {
        category: {shortText: {text: category}},
        item: {shortText: {text: item}},
        index: {numericValue: {value: index}},
        property: {shortText: {text: property}},
    }
});

const PREFERENCES = [
    preference('weather', 'location', 0, 'temperature'),
    preference('phone', 'phone_state', 0, 'battery_level'),
    preference('calendar', 'event', 1, 'name'),
];

const shortText = (property, ...texts) => ({
    instances: texts.map(text => ({properties: {[property]: {shortText: {text}}}}))
});

describe('complications', () => {
    let complications;
    let subscriptions;
    let settings;
    let sendResult;

    const subscriptionTo = category => subscriptions.filter(s => s.request.category === category && s.isActive).pop();
    const deliver = (category, envelope) => subscriptionTo(category).request.onData(envelope);
    const fail = (category, code) => subscriptionTo(category).request.onError({code});
    const sentTexts = () => Pebble.sendAppMessage.mock.calls.map(([dict]) => dict.ComplicationTexts);

    beforeEach(() => {
        jest.useFakeTimers();
        jest.resetModules();
        subscriptions = [];
        settings = {LayoutRowCount: 5, Row0Widget: String(COMPLICATION), Row1Widget: COMPLICATION};
        sendResult = true;
        global.Pebble = {
            subscribeToSource: jest.fn(request => {
                const subscription = {request, isActive: true};
                subscriptions.push(subscription);
                return {unsubscribe: () => { subscription.isActive = false; }};
            }),
            sendAppMessage: jest.fn((dict, onSuccess, onError) => sendResult ? onSuccess() : onError()),
        };
        global.localStorage = {
            getItem: jest.fn(key => key === 'clay-settings' ? JSON.stringify(settings) : null),
            setItem: jest.fn(),
        };
        complications = require('../../../src/js-modern/plugins/complications');
    });

    const startWithPreferences = () => {
        complications.start();
        deliver('preferences', {instances: PREFERENCES});
    };

    it('does nothing if no row shows a complication', () => {
        settings = {LayoutRowCount: 5, Row0Widget: 0, Row5Widget: COMPLICATION};
        complications.start();
        expect(Pebble.subscribeToSource).not.toHaveBeenCalled();
    });

    it('does nothing if the Pebble app has no plugins', () => {
        delete Pebble.subscribeToSource;
        complications.start();
        expect(Pebble.sendAppMessage).not.toHaveBeenCalled();
    });

    it('sends the first readings in the preferred order', () => {
        startWithPreferences();
        deliver('phone', shortText('battery_level', '87%'));
        expect(sentTexts()).toEqual([]);
        deliver('weather', shortText('temperature', '18°C', '12°C'));
        expect(sentTexts()).toEqual(['18*C\n87%']);
    });

    it('skips readings without permission or value', () => {
        startWithPreferences();
        fail('weather', 'PERMISSION_DENIED');
        deliver('phone', shortText('battery_level', '87%'));
        deliver('calendar', shortText('name', 'Lunch', 'Review'));
        expect(sentTexts()).toEqual(['87%\nREVIEW']);
    });

    it('sends fewer texts than rows if there are not enough readings', () => {
        startWithPreferences();
        fail('weather', 'PLUGIN_UNAVAILABLE');
        deliver('calendar', {instances: []});
        deliver('phone', shortText('battery_level', '87%'));
        expect(sentTexts()).toEqual(['87%\n']);
    });

    it('keeps the last value after a temporary error', () => {
        startWithPreferences();
        deliver('weather', shortText('temperature', '18°C'));
        deliver('phone', shortText('battery_level', '87%'));
        fail('weather', 'TIMEOUT');
        jest.runAllTimers();
        expect(sentTexts()).toEqual(['18*C\n87%']);
    });

    it('limits how often it sends, and sends only changes', () => {
        startWithPreferences();
        deliver('weather', shortText('temperature', '18°C'));
        deliver('phone', shortText('battery_level', '87%'));
        deliver('phone', shortText('battery_level', '86%'));
        deliver('phone', shortText('battery_level', '85%'));
        expect(sentTexts()).toHaveLength(1);
        jest.advanceTimersByTime(10 * 1000);
        expect(sentTexts()).toEqual(['18*C\n87%', '18*C\n85%']);
        deliver('phone', shortText('battery_level', '85%'));
        jest.runAllTimers();
        expect(sentTexts()).toHaveLength(2);
    });

    it('tries again after a while if the watch did not receive the message', () => {
        sendResult = false;
        startWithPreferences();
        deliver('weather', shortText('temperature', '18°C'));
        deliver('phone', shortText('battery_level', '87%'));
        sendResult = true;
        jest.advanceTimersByTime(59 * 1000);
        expect(sentTexts()).toHaveLength(1);
        jest.advanceTimersByTime(1000);
        expect(sentTexts()).toEqual(['18*C\n87%', '18*C\n87%']);
    });

    it('sends everything again after a restart of the watchface', () => {
        startWithPreferences();
        complications.resend();
        expect(sentTexts()).toEqual([]);
        deliver('weather', shortText('temperature', '18°C'));
        deliver('phone', shortText('battery_level', '87%'));
        complications.resend();
        expect(sentTexts()).toEqual(['18*C\n87%', '18*C\n87%']);
    });

    it('follows changed preferences and ignores the old readings', () => {
        startWithPreferences();
        const oldWeather = subscriptionTo('weather');
        deliver('preferences', {instances: PREFERENCES});
        expect(subscriptionTo('weather')).toBe(oldWeather);

        deliver('preferences', {instances: [PREFERENCES[1]]});
        expect(oldWeather.isActive).toBe(false);
        oldWeather.request.onData(shortText('temperature', '18°C'));
        deliver('phone', shortText('battery_level', '87%'));
        expect(sentTexts()).toEqual(['87%\n']);
    });

    describe('with selected readings', () => {
        beforeEach(() => {
            settings.Row0Complication = 'calendar/event/name';
            settings.Row0ComplicationEntry = '1';
        });

        it('shows them in their rows, and the preferred ones in the others', () => {
            complications.start();
            deliver('calendar', shortText('name', 'Lunch', 'Review'));
            expect(sentTexts()).toEqual([]);
            deliver('preferences', {instances: PREFERENCES});
            deliver('weather', shortText('temperature', '18°C'));
            expect(sentTexts()).toEqual(['REVIEW\n18*C']);
        });

        it('leaves the row empty without a value', () => {
            startWithPreferences();
            subscriptions.filter(s => s.request.category === 'calendar')[0].request.onError({code: 'PERMISSION_DENIED'});
            deliver('weather', shortText('temperature', '18°C'));
            expect(sentTexts()).toEqual(['\n18*C']);
        });

        it('shows them even if the preferences can not be read', () => {
            complications.start();
            fail('preferences', 'PLUGIN_UNAVAILABLE');
            deliver('calendar', shortText('name', 'Lunch', 'Review'));
            expect(sentTexts()).toEqual(['REVIEW\n']);
        });

        it('does not read the preferences if no row needs them', () => {
            settings.Row1Complication = 'phone/phone_state/battery_level';
            complications.start();
            expect(subscriptionTo('preferences')).toBeUndefined();
            deliver('phone', shortText('battery_level', '87%'));
            deliver('calendar', shortText('name', 'Lunch', 'Review'));
            expect(sentTexts()).toEqual(['REVIEW\n87%']);
        });
    });

    it('unsubscribes when the rows are removed', () => {
        settings.Row0Complication = 'calendar/event/name';
        startWithPreferences();
        settings = {LayoutRowCount: 5, Row0Widget: 0};
        complications.start();
        expect(subscriptions.filter(s => s.isActive)).toEqual([]);
    });

    it.each([
        [{shortText: {text: '72°F'}, numericValue: {value: 72}}, '72°F'],
        [{numericValue: {value: 21.46, unit: '%'}}, '21.5%'],
        [{numericValue: {value: 0}}, '0'],
        [{timestamp: {value: new Date(2026, 0, 1, 9, 5).getTime() / 1000}}, '9:05'],
        [{longText: {text: 'Partly cloudy'}}, 'Partly cloudy'],
        [{boolean: {value: false}}, 'Off'],
        [{image: {}}, ''],
    ])('formats %j as %j', (shapes, expected) => {
        expect(complications.formatShapes(shapes)).toBe(expected);
    });
});
