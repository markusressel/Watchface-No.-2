import {defineConfig} from "eslint/config";
import globals from "globals";
import babelParser from "@babel/eslint-parser";
import path from "node:path";
import {fileURLToPath} from "node:url";
import js from "@eslint/js";
import {FlatCompat} from "@eslint/eslintrc";

const __filename = fileURLToPath(import.meta.url);
const __dirname = path.dirname(__filename);
const compat = new FlatCompat({
    baseDirectory: __dirname,
    recommendedConfig: js.configs.recommended,
    allConfig: js.configs.all
});

// Rules that the existing code still breaks. TODO: change this to "error" after the fixes of #38 are merged.
const REPORT_ONLY = "warn";

export default defineConfig([{
    extends: compat.extends("eslint:recommended"),

    files: ["src/js-modern/**/*.js"],

    languageOptions: {
        globals: {
            ...globals.browser,
            ...globals.node,
            Pebble: "readonly",
            __PEBBLE_RELEASE__: "readonly",
        },

        parser: babelParser,
        ecmaVersion: 2020,
        sourceType: "module",

        parserOptions: {
            requireConfigFile: false,
        },
    },

    rules: {
        // Parameters may be unused, because callbacks have a fixed signature
        "no-unused-vars": [REPORT_ONLY, {args: "none"}],
        "no-prototype-builtins": "off", // Ignore direct .hasOwnProperty() calls
        "no-undef": "error",
        "new-cap": [REPORT_ONLY, {capIsNew: false}], // e.g. "new a.b().c()" calls "a.b" as a constructor
        "no-extend-native": REPORT_ONLY,
        "eqeqeq": "error",
        "no-var": "error",
        "prefer-const": "error",
        "no-useless-return": "error",
        "complexity": [REPORT_ONLY, 20],
    },
}, {
    // Clay turns the exported function into text and runs it in the webview of the config page. Nothing outside of the
    // function exists there. It is written in ES5, so that Babel doesn't need helper functions outside of it.
    files: ["src/js-modern/config/custom-clay.js"],
    rules: {
        "no-restricted-syntax": [REPORT_ONLY, {
            selector: "Program > :not(ExportDefaultDeclaration, EmptyStatement)",
            message: "This runs in a webview, where imports and module variables don't exist.",
        }],
        "no-var": "off",
    },
}]);
