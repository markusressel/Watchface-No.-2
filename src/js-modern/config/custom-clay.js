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

    // Only while one of the rings shows the step goal
    function showStepGoal() {
        var stepGoal = clayConfig.getItemByMessageKey('StepGoal');
        var rings = ['DotRing', 'DotRing2', 'DotRing3'].map(function (messageKey) {
            return clayConfig.getItemByMessageKey(messageKey);
        }).filter(Boolean);
        if (!stepGoal || rings.length === 0) {
            return;
        }

        function update() {
            var isUsed = rings.some(function (ring) { return String(ring.get()) === '2'; });
            stepGoal[isUsed ? 'show' : 'hide']();
        }

        rings.forEach(function (ring) { ring.on('change', update); });
        update();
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
     * Asks what to do with the changes, as the page is about to be closed without saving them.
     * @param {function(): void} onSave
     * @param {function(): void} onDiscard
     * @param {function(): void} onContinue
     * @returns {void}
     */
    function askForUnsavedChanges(onSave, onDiscard, onContinue) {
        var overlay = document.createElement('div');
        overlay.style.cssText = 'position: fixed; top: 0; right: 0; bottom: 0; left: 0; z-index: 20; display: flex; ' +
            'align-items: center; justify-content: center; background: rgba(0, 0, 0, 0.7);';
        var dialog = document.createElement('div');
        dialog.setAttribute('role', 'alertdialog');
        dialog.style.cssText = 'width: 80%; max-width: 20rem; padding: 1rem; border-radius: 0.25rem; ' +
            'background: #484848; text-align: center;';
        var question = document.createElement('p');
        question.textContent = 'Save your changes?';
        question.style.cssText = 'margin-bottom: 0.5rem;';
        dialog.appendChild(question);

        function addButton(label, isPrimary, onClick) {
            var button = document.createElement('button');
            button.type = 'button';
            button.textContent = label;
            button.className = isPrimary ? 'primary' : '';
            button.style.cssText = 'display: block; width: 100%; margin: 0.75rem 0 0;';
            button.addEventListener('click', function () {
                document.body.removeChild(overlay);
                onClick();
            });
            dialog.appendChild(button);
        }

        addButton('Save', true, onSave);
        addButton('Discard', false, onDiscard);
        addButton('Continue editing', false, onContinue);
        overlay.appendChild(dialog);
        document.body.appendChild(overlay);
    }

    /**
     * Adds a small round button next to the save button that keeps the backlight of the watch on. It is hidden at first.
     * @param {function(boolean): void} onChange
     * @returns {HTMLElement}
     */
    function addLightButton(onChange) {
        var isOn = false;
        var button = document.createElement('button');
        button.type = 'button';
        button.innerHTML = '<svg viewBox="0 0 24 24" width="22" height="22" fill="currentColor"><path d="M12 2a7 7 0 0 ' +
            '0-4 12.7V17h8v-2.3A7 7 0 0 0 12 2zM8 18.5h8V20H8zM10 21h4v1h-4z"/></svg>';

        function update() {
            button.style.background = isOn ? '#ff4700' : '#767676';
            button.setAttribute('aria-pressed', String(isOn));
        }

        button.setAttribute('aria-label', 'Keep the backlight of the watch on');
        button.style.cssText = 'position: fixed; right: 0.75rem; bottom: 0.75rem; z-index: 11; width: 2.5rem; ' +
            'min-width: 0; height: 2.5rem; margin: 0; padding: 0; border-radius: 50%; display: none; ' +
            'align-items: center; justify-content: center;';
        button.addEventListener('click', function () {
            isOn = !isOn;
            update();
            onChange(isOn);
        });
        update();
        document.body.appendChild(button);
        return button;
    }

    /**
     * Shows every change on the watch right away, but only until the page is closed: the settings are stored when they
     * are saved with the button. This needs a Pebble app that connects the page with index.js ("configmessage").
     * @param {object} submitItem - The button that saves the settings and closes the page.
     * @returns {void}
     */
    function startPreview(submitItem) {
        if (typeof Pebble === 'undefined' || typeof Pebble.sendMessage !== 'function' ||
            typeof Pebble.addEventListener !== 'function') {
            return;
        }

        // index.js ends the preview if it hears nothing for a while, because the app doesn't tell when the page is closed
        var REPEAT_INTERVAL_MS = 2000;

        var isConnected = false;
        var isSending = false;
        var isClosing = false;
        var savedSettings = getSettings();
        var shownSettings = savedSettings;
        var hasHistoryEntry = false;
        var isLightOn = false;
        var isShownLightOn = false;
        var lightButton = addLightButton(function (isOn) {
            isLightOn = isOn;
            update(false);
        });

        function getSettings() {
            return JSON.stringify(clayConfig.serialize());
        }

        function stop(error) {
            isConnected = false;
            isSending = false;
            lightButton.style.display = 'none';
            console.error('The watch does not show a preview: ' + error);
        }

        // One message at a time. Changes in the meantime are sent together afterwards.
        function update(repeat) {
            var settings = getSettings();
            if (!isConnected || isSending || isClosing ||
                (settings === shownSettings && isLightOn === isShownLightOn && !repeat)) {
                return;
            }
            isSending = true;
            var light = isLightOn;
            var changes = settings === savedSettings ? null : JSON.parse(settings);
            var message = changes || light ? {type: 'preview', settings: changes, light: light} : {type: 'endPreview'};
            Pebble.sendMessage('pkjs', message).then(function (reply) {
                if (!reply || !reply.ok) {
                    stop(reply && reply.error);
                    return;
                }
                isSending = false;
                shownSettings = settings;
                isShownLightOn = light;
                update(false);
            })['catch'](stop);
        }

        // The back gesture of Android first goes back in the history of the page. With an additional entry, the page
        // notices that and can ask. It has to be added after a tap, otherwise the browser skips it.
        function addHistoryEntry() {
            if (!hasHistoryEntry) {
                hasHistoryEntry = true;
                history.pushState({}, '');
            }
        }

        function close() {
            isClosing = true;
            location.href = 'pebblejs://close#';
        }

        function discard() {
            isClosing = true;
            Pebble.sendMessage('pkjs', {type: 'endPreview'}).then(close, close);
        }

        window.addEventListener('popstate', function () {
            hasHistoryEntry = false;
            if (getSettings() === savedSettings) {
                close();
                return;
            }
            askForUnsavedChanges(function () {
                submitItem.$manipulatorTarget[0].click();
            }, discard, addHistoryEntry);
        });

        clayConfig.getAllItems().forEach(function (item) {
            if (item.messageKey) {
                item.on('change', function () {
                    if (getSettings() !== savedSettings) {
                        addHistoryEntry();
                    }
                    update(false);
                });
            }
        });

        setInterval(function () {
            // While the app is in the background, the watch shows the saved settings and has its normal backlight
            if (!document.hidden && (isLightOn || getSettings() !== savedSettings)) {
                update(true);
            }
        }, REPEAT_INTERVAL_MS);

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
                isConnected = true;
                lightButton.style.display = 'flex';
                update(false);
            })['catch'](stop);
        });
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
        showStepGoal();
        showOnlyFor('ShowWeekdayAbbreviation', 'true', [
            clayConfig.getItemByMessageKey('WeekdayAbbreviationUppercase')
        ]);
        var amPmItem = clayConfig.getItemByMessageKey('ShowAmPm');
        if (amPmItem && clayConfig.meta.userData && clayConfig.meta.userData.is24hClock) {
            amPmItem.hide();
        }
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
        startPreview(submitItem);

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
