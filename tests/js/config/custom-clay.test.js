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
 * @param {object} [Pebble] - The API that the Pebble app gives to the page.
 * @param {object} [browser] - More global objects.
 * @returns {{sandbox: object, components: string[]}}
 */
function runInWebview(source, items, Pebble, browser = {}) {
    const sandbox = {alert: jest.fn(), console: {error: jest.fn()}, ...(Pebble && {Pebble}), ...browser};
    const components = [];
    const clayConfig = {
        meta: {userData: browser.userData},
        EVENTS: {AFTER_BUILD: 'AFTER_BUILD'},
        registerComponent: component => components.push(component.name),
        on: (event, callback) => callback(),
        getItemById: id => items[id],
        getItemByMessageKey: key => items[key],
        getItemsByGroup: group => items[group] || [],
        getItemsByType: type => [items[type] || createItem('')],
        getAllItems: () => Object.values(items),
        serialize: () => Object.fromEntries(
            Object.values(items).filter(item => item.messageKey).map(item => [item.messageKey, {value: item.get()}])
        ),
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
    const item = {value, visible: true, listeners: [], $element: {set: jest.fn()}};
    item.get = () => item.value;
    item.show = () => { item.visible = true; };
    item.hide = () => { item.visible = false; };
    item.set = newValue => item.change(newValue);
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

    test('shows the step goal while any ring shows it', () => {
        const rings = [createItem('1'), createItem('0'), createItem('2')];
        const stepGoal = createItem(10000);
        runInWebview(source, {DotRing: rings[0], DotRing2: rings[1], DotRing3: rings[2], StepGoal: stepGoal});

        expect(stepGoal.visible).toBe(true);
        rings[2].change('3');
        expect(stepGoal.visible).toBe(false);
        rings[1].change('2');
        expect(stepGoal.visible).toBe(true);
    });

    test.each([[true, false], [false, true]])('AM/PM with the 24-hour clock: %p, visible: %p', (is24hClock, visible) => {
        const item = createItem(false);
        runInWebview(source, {ShowAmPm: item}, undefined, {userData: {is24hClock}});
        expect(item.visible).toBe(visible);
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

    describe('preview', () => {
        const flushPromises = () => new Promise(resolve => setImmediate(resolve));
        let items, sent, page, onReady, onBack, repeat;

        beforeEach(() => {
            sent = [];
            const withKey = (messageKey, value) => Object.assign(createItem(value), {messageKey});
            items = {
                Theme: withKey('Theme', 'LIGHT'),
                ShowYear: withKey('ShowYear', false),
                hidden_clear_cache: withKey('ClearWeatherCache', false),
                clear_weather_cache_button: createItem('Clear'),
                submit: Object.assign(createItem('Save Settings'), {$manipulatorTarget: [{click: jest.fn()}]}),
            };
        });

        const createElement = () => {
            const element = {style: {}, children: [], setAttribute: () => {}};
            element.appendChild = child => element.children.push(child);
            element.removeChild = child => element.children.splice(element.children.indexOf(child), 1);
            element.addEventListener = (type, callback) => { element.click = callback; };
            return element;
        };
        const open = () => {
            page = runInWebview(source, items, {
                addEventListener: (type, callback) => { onReady = callback; },
                sendMessage: (target, message) => new Promise((resolve, reject) => {
                    sent.push({target, message: JSON.parse(JSON.stringify(message)), resolve, reject});
                }),
            }, {
                window: {addEventListener: (type, callback) => { onBack = callback; }},
                document: {hidden: false, body: createElement(), createElement},
                history: {pushState: jest.fn()},
                location: {href: ''},
                setInterval: callback => { repeat = callback; },
            });
        };
        const reply = async (answer = {ok: true}) => {
            const {target, message, resolve} = sent.shift();
            expect(target).toBe('pkjs');
            resolve(answer);
            await flushPromises();
            return message;
        };
        const connect = async () => {
            open();
            onReady({target: 'plugin'});
            expect(sent).toHaveLength(0);
            onReady({target: 'pkjs'});
            expect(await reply()).toEqual({type: 'hello'});
        };
        // The button for the light comes first
        const lightButton = () => page.sandbox.document.body.children[0];
        const dialogButton = label => page.sandbox.document.body.children[1].children[0].children
            .find(child => child.textContent === label);

        test('keeps the button visible, and works without the API of the app', () => {
            runInWebview(source, items);
            expect(items.submit.$element.set).toHaveBeenCalledWith(expect.objectContaining({$position: 'sticky'}));
            items.Theme.change('DARK');
        });

        test('shows a change right away, and repeats it', async () => {
            await connect();
            repeat();
            expect(sent).toHaveLength(0);
            items.Theme.change('DARK');
            const message = await reply();
            expect(message.type).toBe('preview');
            expect(message.settings.Theme).toEqual({value: 'DARK'});
            expect(sent).toHaveLength(0);
            repeat();
            expect(await reply()).toEqual(message);
            page.sandbox.document.hidden = true;
            repeat();
            expect(sent).toHaveLength(0);
        });

        test('keeps the light on, also without any changes', async () => {
            await connect();
            expect(lightButton().style.display).toBe('flex');
            lightButton().click();
            expect(await reply()).toEqual({type: 'preview', settings: null, light: true});
            repeat();
            expect(await reply()).toEqual({type: 'preview', settings: null, light: true});
            items.Theme.change('DARK');
            expect(await reply()).toMatchObject({settings: {Theme: {value: 'DARK'}}, light: true});
            lightButton().click();
            expect(await reply()).toMatchObject({settings: {Theme: {value: 'DARK'}}, light: false});
            items.Theme.change('LIGHT');
            expect(await reply()).toEqual({type: 'endPreview'});
            expect(sent).toHaveLength(0);
        });

        test('hides the button for the light without a connection', async () => {
            open();
            expect(lightButton().style.display).not.toBe('flex');
            onReady({target: 'pkjs'});
            await reply();
            items.Theme.change('DARK');
            await reply({error: 'did not answer'});
            expect(lightButton().style.display).toBe('none');
        });

        test('ends when all changes are undone', async () => {
            await connect();
            items.Theme.change('DARK');
            await reply();
            items.Theme.change('LIGHT');
            expect(await reply()).toEqual({type: 'endPreview'});
            repeat();
            expect(sent).toHaveLength(0);
        });

        test('shows changes made before the connection', async () => {
            open();
            items.Theme.change('DARK');
            expect(sent).toHaveLength(0);
            onReady({target: 'pkjs'});
            await reply();
            expect((await reply()).settings.Theme.value).toBe('DARK');
        });

        test('sends one message at a time, with all changes in the meantime', async () => {
            await connect();
            items.Theme.change('DARK');
            items.Theme.change('OCEAN_D');
            items.ShowYear.change(true);
            repeat();
            expect(sent).toHaveLength(1);
            await reply();
            expect(sent).toHaveLength(1);
            const {settings} = await reply();
            expect(settings.Theme.value).toBe('OCEAN_D');
            expect(settings.ShowYear.value).toBe(true);
            expect(sent).toHaveLength(0);
        });

        test('continues after an error once the connection is back', async () => {
            await connect();
            items.Theme.change('DARK');
            await reply({error: 'did not answer'});
            expect(page.sandbox.console.error).toHaveBeenCalledTimes(1);
            repeat();
            expect(sent).toHaveLength(0);
            onReady({target: 'pkjs'});
            await reply();
            expect((await reply()).settings.Theme.value).toBe('DARK');
        });

        test('going back asks only if there are changes', async () => {
            await connect();
            expect(page.sandbox.history.pushState).not.toHaveBeenCalled();
            items.Theme.change('DARK');
            items.ShowYear.change(true);
            expect(page.sandbox.history.pushState).toHaveBeenCalledTimes(1);
            items.Theme.change('LIGHT');
            items.ShowYear.change(false);
            onBack();
            expect(page.sandbox.document.body.children).toHaveLength(1);
            expect(page.sandbox.location.href).toBe('pebblejs://close#');
        });

        test('going back can save', async () => {
            await connect();
            items.Theme.change('DARK');
            onBack();
            dialogButton('Save').click();
            expect(items.submit.$manipulatorTarget[0].click).toHaveBeenCalledTimes(1);
            expect(page.sandbox.location.href).toBe('');
        });

        test('going back can discard', async () => {
            await connect();
            items.Theme.change('DARK');
            await reply();
            onBack();
            dialogButton('Discard').click();
            expect(await reply()).toEqual({type: 'endPreview'});
            expect(page.sandbox.location.href).toBe('pebblejs://close#');
            repeat();
            expect(sent).toHaveLength(0);
        });

        test('going back can continue, and asks again the next time', async () => {
            await connect();
            items.Theme.change('DARK');
            onBack();
            dialogButton('Continue editing').click();
            expect(page.sandbox.document.body.children).toHaveLength(1);
            expect(page.sandbox.history.pushState).toHaveBeenCalledTimes(2);
            onBack();
            expect(dialogButton('Save')).toBeTruthy();
        });
    });

    test('survives being inserted with String.replace()', () => {
        // Clay inserts the source as a replacement string, in which "$&", "$'", "$`" and "$$" have a special meaning
        expect('FN'.replace('FN', source)).toBe(source);
    });
});
