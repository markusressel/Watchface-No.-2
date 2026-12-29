#!/usr/bin/env python3
import argparse
import base64
import json
import os.path
import re
import time


AUTO_GENERATED_HEADER = """// ==========================================================
// AUTO-GENERATED FILE - DO NOT EDIT MANUALLY!
// This file is generated during compile time from src/js-config/configPage.js
// =========================================================="""

def extract_config_items(config):
    items = []
    if isinstance(config, list):
        for item in config:
            items.extend(extract_config_items(item))
    elif isinstance(config, dict):
        if 'messageKey' in config:
            items.append(config)
        if 'items' in config:
            items.extend(extract_config_items(config['items']))
    return items


def resolve_resource_placeholders(content):
    pattern = r'resource:([a-zA-Z0-9_\-\./]+)'
    
    def replace_match(match):
        rel_path = match.group(1)
        possible_paths = [
            os.path.join('src', 'js-resources', rel_path),
            os.path.join(rel_path)
        ]
        
        for p in possible_paths:
            if os.path.exists(p):
                ext = os.path.splitext(p)[1].lower()
                mime = "image/png"
                if ext in (".jpg", ".jpeg"):
                    mime = "image/jpeg"
                elif ext == ".gif":
                    mime = "image/gif"
                elif ext == ".svg":
                    mime = "image/svg+xml"
                
                with open(p, 'rb') as img_f:
                    b64_data = base64.b64encode(img_f.read()).decode('utf-8')
                return f"data:{mime};base64,{b64_data}"
                
        print(f"Warning: Resource file '{rel_path}' not found!")
        return match.group(0)
        
    return re.sub(pattern, replace_match, content)


def read_and_parse_config():
    with open('src/js-config/configPage.js', 'r') as f:
        content = f.read()

    # Preprocess placeholders to inline base64 images
    content = resolve_resource_placeholders(content)

    # Write the fully resolved configPage.js file to the generated directory
    out_dir = os.path.join('src', 'js-modern', 'generated')
    if not os.path.exists(out_dir):
        os.makedirs(out_dir)

    with open(os.path.join(out_dir, 'configPage.js'), 'w') as f:
        f.write(AUTO_GENERATED_HEADER + "\n" + content)

    # Remove JavaScript module export to make it valid JSON
    json_content = content.replace('export default ', '').strip()
    if json_content.endswith(';'):
        json_content = json_content[:-1]

    # Remove trailing commas
    json_content = re.sub(r',\s*([\]}])', r'\1', json_content)

    try:
        return json.loads(json_content)
    except json.JSONDecodeError as e:
        print(f"Error decoding JSON from configPage.js: {e}")
        exit(1)


def generate_js_content(items):
    defaults_lines = []
    platform_defaults = {}
    getters_setters_lines = []
    coerce_lines = []

    for item in items:
        key = item['messageKey']
        default_val = item.get('defaultValue')
        item_type = item.get('type')

        if default_val is not None:
            if isinstance(default_val, bool):
                js_type = "Boolean"
                default_str = str(default_val).lower()
            elif isinstance(default_val, (int, float)):
                js_type = "Number"
                default_str = str(default_val)
            else:
                js_type = "String"
                default_str = f"'{default_val}'"
        else:
            if item_type == 'toggle':
                js_type = "Boolean"
                default_str = "false"
            elif item_type in ('slider', 'select'):
                js_type = "Number"
                default_str = "0"
            else:
                js_type = "String"
                default_str = "''"

        defaults_lines.append(f"        {key}: {default_str},")
        for platform, value in item.get('platformDefaultValues', {}).items():
            platform_defaults.setdefault(platform, {})[key] = value
        getters_setters_lines.append(f"    get {key}() {{ return this._settings.{key}; }}")
        getters_setters_lines.append(f"    set {key}(val) {{ this._settings.{key} = {js_type}(val); }}")
        getters_setters_lines.append("")
        coerce_lines.append(f"        this._settings.{key} = {js_type}(this._settings.{key});")

    js_lines = [
        AUTO_GENERATED_HEADER,
        "",
        "/**",
        " * @class Settings",
        " * @classdesc A class to manage user settings.",
        " */",
        "export default class Settings {",
        "    _DEFAULTS = {",
    ]
    js_lines.extend(defaults_lines)
    js_lines.extend([
        "    };",
        "",
        "    // Differences on some watches",
        "    _PLATFORM_DEFAULTS = {",
        *(f"        {platform}: {json.dumps(values)}," for platform, values in platform_defaults.items()),
        "    };",
        "",
        "    _settings;",
        "",
        "    /**",
        "     * @param {object} persistedSettings - The stored settings, all others get their default value.",
        "     * @param {string} [platform] - The platform of the watch, some have different default values.",
        "     */",
        "    constructor(persistedSettings, platform = 'unknown') {",
        "        this._settings = Object.assign(",
        "            {}, this._DEFAULTS, this._PLATFORM_DEFAULTS[platform], persistedSettings || {}",
        "        );",
    ])
    js_lines.extend(coerce_lines)
    js_lines.extend([
        "    }",
        ""
    ])
    js_lines.extend(getters_setters_lines)
    js_lines.extend([
        "    toJSON() {",
        "        return this._settings;",
        "    }",
        "}"
    ])
    return js_lines


def write_settings_js(js_lines):
    out_dir = os.path.join('src', 'js-modern', 'generated')
    if not os.path.exists(out_dir):
        os.makedirs(out_dir)

    with open(os.path.join(out_dir, 'settings.js'), 'w') as f:
        f.write('\n'.join(js_lines))


def generate_settings_js():
    print("Generating src/js-modern/generated/settings.js from src/js-config/configPage.js...")
    config = read_and_parse_config()
    items = extract_config_items(config)
    js_lines = generate_js_content(items)
    write_settings_js(js_lines)

def generate_version_h():
    print("Generating src/c/generated/version.h from package.json...")
    with open('package.json', 'r') as f:
        pkg = json.load(f)
    version = pkg.get('version', '1.0.0')

    # Check if PEBBLE_RELEASE environment variable is set to '1'
    is_release = os.environ.get('PEBBLE_RELEASE') == '1'
    if is_release:
        version_str = version
    else:
        # Debug/development build: append timestamp suffix
        version_str = f"{version}-debug-{int(time.time())}"

    out_dir = os.path.join('src', 'c', 'generated')
    if not os.path.exists(out_dir):
        os.makedirs(out_dir)

    version_h_content = f"""// ==========================================================
// AUTO-GENERATED FILE - DO NOT EDIT MANUALLY!
// This file is generated during compile time from package.json
// ==========================================================
#pragma once

#define WF_APP_VERSION "{version_str}"
"""
    with open(os.path.join(out_dir, 'version.h'), 'w') as f:
        f.write(version_h_content)


def generate_settings_test_header(path):
    """
    Generates the data for tests/c/settings_consistency_test.c: the message keys of package.json, and the default and
    all other values that the config page can send for each setting.
    """
    with open('package.json', 'r') as f:
        message_keys = json.load(f)['pebble']['messageKeys']

    def tuple_literal(value):
        if isinstance(value, str):
            return f'{{.text = {json.dumps(value)}}}'
        return f'{{.number = {int(value)}}}'

    lines = [AUTO_GENERATED_HEADER, "#pragma once", ""]
    lines.extend(f"uint32_t MESSAGE_KEY_{key} = {10000 + i};" for i, key in enumerate(message_keys))
    lines.extend(["", "static const TestSetting TEST_SETTINGS[] = {"])
    for item in extract_config_items(read_and_parse_config()):
        key = item['messageKey']
        if key not in message_keys:
            raise SystemExit(f"{key} is on the config page, but not in pebble.messageKeys of package.json")
        if item['type'] == 'toggle':
            values = [False, True]
        elif item['type'] == 'slider':
            values = [item['min'], item['max']]
        elif item['type'] == 'color':
            values = ['0x000000', '0xFFFFFF', '0x5500AA']
        else:
            values = [option['value'] for option in item['options']]

        def test_setting(default):
            sorted_values = [default] + [value for value in values if value != default]
            literals = ", ".join(tuple_literal(value) for value in sorted_values)
            return f'    {{"{key}", &MESSAGE_KEY_{key}, {len(sorted_values)}, {{{literals}}}}},'

        platform_defaults = item.get('platformDefaultValues', {})
        for i, (platform, value) in enumerate(platform_defaults.items()):
            lines.append(f"#{'elif' if i else 'if'} defined(PBL_PLATFORM_{platform.upper()})")
            lines.append(test_setting(value))
        if platform_defaults:
            lines.append("#else")
        lines.append(test_setting(item['defaultValue']))
        if platform_defaults:
            lines.append("#endif")
    lines.append("};")

    with open(path, 'w') as f:
        f.write("\n".join(lines) + "\n")


def generate_resource_ids_test_header(path):
    """Generates the ids of the resources in package.json, which the Pebble SDK defines for the watch."""
    with open('package.json', 'r') as f:
        media = json.load(f)['pebble']['resources']['media']
    lines = ["#pragma once", ""]
    lines.extend(f"#define RESOURCE_ID_{resource['name']} {i}" for i, resource in enumerate(media, start=1))
    with open(path, 'w') as f:
        f.write("\n".join(lines) + "\n")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Generate code and settings")
    args = parser.parse_args()
    generate_settings_js()
    generate_version_h()

