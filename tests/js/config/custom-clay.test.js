const path = require('path');
const {execFileSync} = require('child_process');
const vm = require('vm');
const {minify_sync: minifySync} = require('terser');

const PROJECT_DIR = path.join(__dirname, '../../..');

/**
 * Returns the source text that Clay embeds in the config page: the transpiled function, serialized with toString().
 * @param {boolean} minify - Whether to minify the module first, like the release build does.
 * @returns {string}
 */
function getSerializedFunction(minify) {
    // @babel/core is an ES module, which Jest can't load. The CLI is also what the build uses.
    let code = execFileSync(
        process.execPath,
        [path.join(PROJECT_DIR, 'node_modules/.bin/babel'), 'src/js-modern/config/custom-clay.js'],
        {cwd: PROJECT_DIR, encoding: 'utf8', stdio: ['ignore', 'pipe', 'ignore']}
    );
    if (minify) {
        // same options as "terser -c -m"
        code = minifySync(code, {compress: true, mangle: true}).code;
    }
    const module = {exports: {}};
    new Function('module', 'exports', 'require', code)(module, module.exports, () => ({}));
    return module.exports.default.toString();
}

/**
 * Runs the serialized function in an empty global scope, like the webview does.
 * @param {string} source
 * @param {object} items - The config page items by id.
 * @returns {{sandbox: object, components: string[]}}
 */
function runInWebview(source, items) {
    const sandbox = {alert: jest.fn(), console: {error: jest.fn()}};
    const components = [];
    const clayConfig = {
        EVENTS: {AFTER_BUILD: 'AFTER_BUILD'},
        registerComponent: component => components.push(component.name),
        on: (event, callback) => callback(),
        getItemById: id => items[id],
        getItemByMessageKey: key => items[key],
        getItemsByGroup: group => items[group] || [],
    };
    const customFn = vm.runInNewContext('(' + source + ')', sandbox);
    customFn.call(clayConfig, {_: {}, $: {}, HTML: {}});
    return {sandbox, components};
}

/**
 * Creates a config page item that remembers whether it is visible.
 * @param {*} value - The value of the item.
 * @returns {object}
 */
const createItem = value => {
    const item = {value, visible: true, listeners: []};
    item.get = () => item.value;
    item.show = () => { item.visible = true; };
    item.hide = () => { item.visible = false; };
    item.on = (event, callback) => item.listeners.push(callback);
    item.change = newValue => {
        item.value = newValue;
        item.listeners.forEach(callback => callback());
    };
    return item;
};

describe.each([['transpiled', false], ['transpiled and minified', true]])('custom-clay.js (%s)', (name, minify) => {
    const source = getSerializedFunction(minify);

    test('registers the custom components', () => {
        const {components} = runInWebview(source, {});
        expect(components).toEqual(['markdown', 'subheader']);
    });

    test('reports missing items without a ReferenceError', () => {
        const {sandbox} = runInWebview(source, {Row0Widget: createItem('0')});
        // the complication settings of the row, and the button
        expect(sandbox.console.error).toHaveBeenCalledTimes(2);
    });

    test('shows the complication settings only for complication rows', () => {
        const widget = createItem('0');
        const reading = createItem('auto');
        const entry = createItem('0');
        runInWebview(source, {Row2Widget: widget, row2_complication: reading, row2_complication_entry: entry});

        expect([reading.visible, entry.visible]).toEqual([false, false]);
        widget.change('7');
        expect([reading.visible, entry.visible]).toEqual([true, false]);
        reading.change('phone/phone_state/battery_level');
        expect([reading.visible, entry.visible]).toEqual([true, true]);
        widget.change('1');
        expect([reading.visible, entry.visible]).toEqual([false, false]);
    });

    test('hides the rows above the row count', () => {
        const rowCount = createItem(5);
        const widget = createItem('7');
        const reading = createItem('phone/phone_state/battery_level');
        const entry = createItem('0');
        runInWebview(source, {
            LayoutRowCount: rowCount, Row5Widget: widget, row5_complication: reading, row5_complication_entry: entry
        });

        expect([widget.visible, reading.visible, entry.visible]).toEqual([false, false, false]);
        rowCount.change(6);
        expect([widget.visible, reading.visible, entry.visible]).toEqual([true, true, true]);
    });

    test('shows the colors only for the custom theme', () => {
        const theme = createItem('LIGHT');
        const colors = [createItem(0), createItem(0)];
        runInWebview(source, {Theme: theme, colors});

        expect(colors.map(item => item.visible)).toEqual([false, false]);
        theme.change('OCEAN_D');
        expect(colors.some(color => color.visible)).toBe(false);
        theme.change('CUSTOM');
        expect(colors.map(item => item.visible)).toEqual([true, true]);
    });

    test('hides the adjustments of the theme for the custom theme', () => {
        const theme = createItem('CUSTOM');
        const contrast = createItem(1);
        const intensity = createItem(3);
        runInWebview(source, {Theme: theme, ThemeContrast: contrast, ThemeIntensity: intensity});

        expect([contrast.visible, intensity.visible]).toEqual([false, false]);
        theme.change('LIGHT');
        expect([contrast.visible, intensity.visible]).toEqual([true, true]);
    });

    test.each([
        ['DotRing', '1', '2', 'StepGoal'],
        ['ShowWeekdayAbbreviation', false, true, 'WeekdayAbbreviationUppercase'],
        ['ToggleDotAutoScale', true, false, 'SliderDotScaleFactorPercent'],
    ])('%s hides settings without an effect', (key, valueWithoutEffect, value, dependentKey) => {
        const item = createItem(valueWithoutEffect);
        const dependentItem = createItem(0);
        runInWebview(source, {[key]: item, [dependentKey]: dependentItem});

        expect(dependentItem.visible).toBe(false);
        item.change(value);
        expect(dependentItem.visible).toBe(true);
    });

    test('queues clearing the weather cache on click', () => {
        const button = {on: jest.fn()};
        const toggle = {hide: jest.fn(), set: jest.fn()};
        const {sandbox} = runInWebview(source, {clear_weather_cache_button: button, hidden_clear_cache: toggle});

        button.on.mock.calls[0][1]();

        expect(toggle.hide).toHaveBeenCalled();
        expect(toggle.set).toHaveBeenCalledWith(true);
        expect(sandbox.alert).toHaveBeenCalledTimes(1);
    });

    test('reports a failure to queue clearing the weather cache', () => {
        const button = {on: jest.fn()};
        const toggle = {
            hide: jest.fn(), set: () => {
                throw new Error('broken');
            }
        };
        const {sandbox} = runInWebview(source, {clear_weather_cache_button: button, hidden_clear_cache: toggle});

        sandbox.console.error.mockClear();
        button.on.mock.calls[0][1]();

        expect(sandbox.console.error).toHaveBeenCalledTimes(1);
        expect(sandbox.alert).toHaveBeenCalledWith('Failed to queue cache clear: broken');
    });

    test('survives being inserted with String.replace()', () => {
        // Clay inserts the source as a replacement string, in which "$&", "$'", "$`" and "$$" have a special meaning
        expect('FN'.replace('FN', source)).toBe(source);
    });
});
