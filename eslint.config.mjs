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
        "no-unused-vars": ["error", {args: "none"}],
        "no-prototype-builtins": "off", // Ignore direct .hasOwnProperty() calls
        "no-undef": "error",
        "new-cap": ["error", {capIsNew: false}], // e.g. "new a.b().c()" calls "a.b" as a constructor
        "no-extend-native": "error",
        "eqeqeq": "error",
        "no-var": "error",
        "prefer-const": "error",
        "no-useless-return": "error",
        "complexity": ["error", 20],
    },
}, {
    // Clay turns the exported function into text and runs it in the webview of the config page. Nothing outside of the
    // function exists there. It is written in ES5, so that Babel doesn't need helper functions outside of it.
    files: ["src/js-modern/config/custom-clay.js"],
    rules: {
        "no-restricted-syntax": ["error", {
            selector: "Program > :not(ExportDefaultDeclaration, EmptyStatement)",
            message: "This runs in a webview, where imports and module variables don't exist.",
        }],
        "no-var": "off",
    },
}]);
