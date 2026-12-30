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

    // The page is long, so the button stays visible at the bottom of the screen. It reaches a bit below it, as browsers
    // round the position and would show a line of the content there.
    function keepVisible(item) {
        item.$element.set({
            $position: 'sticky', $bottom: '-4px', $zIndex: '10', $margin: '0', $padding: '0.5rem 0 0.75rem',
            $backgroundColor: '#333333'
        });
    }

    /**
     * Sends every change to index.js right away, which stores it and updates the watch. This needs a Pebble app that
     * connects the page with index.js ("configmessage"). Without it, the settings are only sent with the button.
     * @param {object} submitItem - The button that saves the settings and closes the page.
     * @param {function(object): void} onSent - Called with the settings that index.js has received.
     * @returns {{isLive: function(): boolean}}
     */
    function startLiveUpdates(submitItem, onSent) {
        var isLive = false;
        var isSending = false;
        var saveLabel = submitItem.get();
        var deliveredSettings = JSON.stringify(clayConfig.serialize());

        function stop(error) {
            isLive = false;
            isSending = false;
            submitItem.set(saveLabel);
            console.error('Changes are not sent right away: ' + error);
        }

        // One message at a time. Changes in the meantime are sent together afterwards.
        function sendChanges() {
            var settings = JSON.stringify(clayConfig.serialize());
            if (!isLive || isSending || settings === deliveredSettings) {
                return;
            }
            isSending = true;
            Pebble.sendMessage('pkjs', {type: 'settings', settings: JSON.parse(settings)}).then(function (reply) {
                if (!reply || !reply.ok) {
                    stop(reply && reply.error);
                    return;
                }
                isSending = false;
                deliveredSettings = settings;
                onSent(JSON.parse(settings));
                sendChanges();
            })['catch'](stop);
        }

        if (typeof Pebble !== 'undefined' && typeof Pebble.sendMessage === 'function' &&
            typeof Pebble.addEventListener === 'function') {
            clayConfig.getAllItems().forEach(function (item) {
                if (item.messageKey) {
                    item.on('change', sendChanges);
                }
            });
            // Also called if index.js was ready before
            Pebble.addEventListener('ready', function (event) {
                if (event.target !== 'pkjs') {
                    return;
                }
                Pebble.sendMessage('pkjs', {type: 'hello'}).then(function (reply) {
                    if (!reply || !reply.ok) {
                        stop(reply && reply.error);
                        return;
                    }
                    isLive = true;
                    submitItem.set('Done');
                    sendChanges();
                })['catch'](stop);
            });
        }

        return {
            isLive: function () {
                return isLive;
            }
        };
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

        var submitItem = clayConfig.getItemsByType('submit')[0];
        keepVisible(submitItem);
        var liveUpdates = startLiveUpdates(submitItem, function (settings) {
            // Otherwise every later change would clear the weather again
            if (settings.ClearWeatherCache && settings.ClearWeatherCache.value) {
                hiddenClearCacheToggle.set(false);
            }
        });

        clearWeatherButton.on('click', function () {
            try {
                // We set the hidden toggle to true. 
                // When the settings are sent, index.js will see this and clear the cache.
                hiddenClearCacheToggle.set(true);

                // Provide feedback to the user
                alert(liveUpdates.isLive() ? "The weather is being loaded again."
                    : "Cache will be cleared when you click 'Save Settings'.");

                // Optional: change button text to indicate it's queued
                // clearWeatherButton.set("Cache will clear on Save");
            } catch (e) {
                console.error("Error queueing weather cache clear: " + e);
                alert("Failed to queue cache clear: " + e.message);
            }
        });
    });
};
