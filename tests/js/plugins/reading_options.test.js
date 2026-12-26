import {addReadingOptions, parseReading} from '../../../src/js-modern/plugins/reading_options';

const AUTOMATIC = {label: 'Automatic', value: 'auto'};

const createConfig = () => [
    {type: 'heading'},
    {
        type: 'section', items: [
            {messageKey: 'Row0Widget', options: [{label: 'Weather', value: 0}]},
            {messageKey: 'Row0Complication', options: [AUTOMATIC]},
            {messageKey: 'Row0ComplicationEntry', options: [{label: 'First', value: 0}]},
        ]
    }
];

const PLUGINS = [
    {
        name: 'Weather', sources: [{
            category: 'weather', items: ['location'],
            properties: {
                feels_like: ['numericValue', 'shortText'],
                condition_image: ['image'],
                hourly_temperature: ['series.numericValue'],
            }
        }]
    },
    {name: 'MET', sources: [{category: 'weather', items: ['location'], properties: {feels_like: ['shortText']}}]},
    {name: 'Phone', sources: [{category: 'phone', items: ['phone_state'], properties: {wifi: ['boolean']}}]},
    {name: 'Preferences', sources: [{category: 'preferences', items: ['units'], properties: {clock: ['shortText']}}]},
    {name: 'Bad', sources: [{category: 'x', items: ["</script>$'"], properties: {a: ['shortText']}}]},
];

describe('reading options', () => {
    const optionsFor = selected => {
        const config = createConfig();
        addReadingOptions(config, {Row0Complication: selected});
        return config[1].items[1].options;
    };

    beforeEach(() => {
        global.Pebble = {enumeratePlugins: () => PLUGINS};
    });

    it('offers every reading once that can be shown as text', () => {
        expect(optionsFor('auto')).toEqual([
            AUTOMATIC,
            {label: 'Phone', value: [{label: 'Phone state: wifi', value: 'phone/phone_state/wifi'}]},
            {label: 'Weather', value: [{label: 'Location: feels like', value: 'weather/location/feels_like'}]},
        ]);
    });

    it('does not touch the other settings, and can be repeated', () => {
        const config = createConfig();
        addReadingOptions(config, {Row0Complication: 'auto'});
        addReadingOptions(config, {Row0Complication: 'auto'});
        expect(config[1].items[0]).toEqual(createConfig()[1].items[0]);
        expect(config[1].items[2]).toEqual(createConfig()[1].items[2]);
        expect(config[1].items[1].options).toHaveLength(3);
    });

    it('keeps a selection whose plugin was removed', () => {
        expect(optionsFor('finance/stock/price').pop()).toEqual(
            {label: 'Stock: price (not available)', value: 'finance/stock/price'}
        );
    });

    it.each([
        ['missing', undefined],
        ['broken', () => { throw new Error('broken'); }],
    ])('offers only the automatic selection if plugins are %s', (name, enumeratePlugins) => {
        global.Pebble = {enumeratePlugins};
        expect(optionsFor('auto')).toEqual([AUTOMATIC]);
    });

    it('parses values', () => {
        expect(parseReading('a/b/c')).toEqual({category: 'a', item: 'b', property: 'c'});
        expect(parseReading('auto')).toBeNull();
        expect(parseReading(undefined)).toBeNull();
    });
});
