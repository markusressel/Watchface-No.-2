/**
 * Custom code for the config page.
 *
 * Clay serializes this function to source text and runs it in the webview of the config page.
 * It must be self-contained: imports and module variables don't exist there.
 *
 * @param {object} minified - The minified.js library, provided by Clay.
 * @returns {void}
 */
export default function (minified) {
    var clayConfig = this;

    // Clay's own components have these methods, custom ones have to bring them along
    function hide() {
        this.$element.set('+hide');
        return this;
    }

    function show() {
        this.$element.set('-hide');
        return this;
    }

    var markdownComponent = {
        name: 'markdown',
        template: '<div class="clay-item clay-item-markdown"></div>',
        style: '.clay-item-markdown { white-space: pre-wrap; padding: 0 0.75rem; } ' +
            '.clay-item-markdown b, .clay-item-markdown strong { font-weight: bold !important; } ' +
            '.clay-item-markdown ul { list-style-type: disc !important; margin: 0.5rem 0 !important; padding-left: 1.5rem !important; } ' +
            '.clay-item-markdown li { display: list-item !important; margin-bottom: 0.2rem !important; }',
        initialize: function (min, clayConfig) {
            this.$element.ht(this.config.defaultValue || '');
        },
        manipulator: {
            get: function () {
                return this.config.defaultValue;
            },
            set: function (value) {
                this.$element.ht(value);
            },
            hide: hide,
            show: show
        }
    };

    var subheaderComponent = {
        name: 'subheader',
        template: '<div class="clay-item clay-item-subheader"></div>',
        style: '.clay-item-subheader { text-align: center; padding: 0.5rem 0.75rem; } ' +
            '.clay-item-subheader b { font-weight: bold !important; }',
        initialize: function (min, clayConfig) {
            this.$element.ht('<b>' + (this.config.defaultValue || '') + '</b>');
        },
        manipulator: {
            get: function () {
                return this.config.defaultValue;
            },
            set: function (value) {
                this.$element.ht('<b>' + value + '</b>');
            },
            hide: hide,
            show: show
        }
    };

    clayConfig.registerComponent(markdownComponent);
    clayConfig.registerComponent(subheaderComponent);

    // The data of a row can only be selected if the row shows a complication
    var COMPLICATION_WIDGET = '7';

    function showItemsOfRow(row) {
        var widgetItem = clayConfig.getItemByMessageKey('Row' + row + 'Widget');
        if (!widgetItem) {
            return; // the watch doesn't have this row
        }
        var readingItem = clayConfig.getItemById('row' + row + '_complication');
        var entryItem = clayConfig.getItemById('row' + row + '_complication_entry');
        if (!readingItem || !entryItem) {
            console.error('Could not find the complication settings of row ' + row);
            return;
        }
        // Only on watches with a variable number of rows
        var rowCountItem = clayConfig.getItemByMessageKey('LayoutRowCount');

        function update() {
            var isVisible = !rowCountItem || row < Number(rowCountItem.get());
            var isComplication = isVisible && String(widgetItem.get()) === COMPLICATION_WIDGET;
            var isAutomatic = readingItem.get() === 'auto';
            widgetItem[isVisible ? 'show' : 'hide']();
            readingItem[isComplication ? 'show' : 'hide']();
            entryItem[isComplication && !isAutomatic ? 'show' : 'hide']();
        }

        widgetItem.on('change', update);
        readingItem.on('change', update);
        if (rowCountItem) {
            rowCountItem.on('change', update);
        }
        update();
    }

    // Hides items that have no effect because of the value of another setting. Items that the watch doesn't have are
    // missing on the page.
    function showIf(messageKey, isVisibleFor, items) {
        var item = clayConfig.getItemByMessageKey(messageKey);
        if (!item) {
            return;
        }

        function update() {
            var isVisible = isVisibleFor(String(item.get()));
            items.forEach(function (dependentItem) {
                if (dependentItem) {
                    dependentItem[isVisible ? 'show' : 'hide']();
                }
            });
        }

        item.on('change', update);
        update();
    }

    function showOnlyFor(messageKey, value, items) {
        showIf(messageKey, function (current) { return current === value; }, items);
    }

    function hideFor(messageKey, value, items) {
        showIf(messageKey, function (current) { return current !== value; }, items);
    }

    clayConfig.on(clayConfig.EVENTS.AFTER_BUILD, function () {
        for (var row = 0; row < 7; row++) {
            showItemsOfRow(row);
        }
        showOnlyFor('Theme', 'CUSTOM', clayConfig.getItemsByGroup('colors'));
        hideFor('Theme', 'CUSTOM', [
            clayConfig.getItemByMessageKey('ThemeContrast'),
            clayConfig.getItemByMessageKey('ThemeIntensity')
        ]);
        showOnlyFor('DotRing', '2', [clayConfig.getItemByMessageKey('StepGoal')]);
        showOnlyFor('ShowWeekdayAbbreviation', 'true', [
            clayConfig.getItemByMessageKey('WeekdayAbbreviationUppercase')
        ]);
        showOnlyFor('ToggleDotAutoScale', 'false', [
            clayConfig.getItemByMessageKey('SliderDotScaleFactorPercent')
        ]);

        var clearWeatherButton = clayConfig.getItemById('clear_weather_cache_button');
        var hiddenClearCacheToggle = clayConfig.getItemById('hidden_clear_cache');

        if (!clearWeatherButton || !hiddenClearCacheToggle) {
            console.error("Could not find components for weather cache clearing");
            return;
        }

        // Initially hide the toggle, we'll show it or just use it silently
        hiddenClearCacheToggle.hide();

        clearWeatherButton.on('click', function () {
            try {
                // We set the hidden toggle to true. 
                // When the user clicks "Save", index.js will see this and clear the cache.
                hiddenClearCacheToggle.set(true);

                // Provide feedback to the user
                alert("Cache will be cleared when you click 'Save Settings'.");

                // Optional: change button text to indicate it's queued
                // clearWeatherButton.set("Cache will clear on Save");
            } catch (e) {
                console.error("Error queueing weather cache clear: " + e);
                alert("Failed to queue cache clear: " + e.message);
            }
        });
    });
};
