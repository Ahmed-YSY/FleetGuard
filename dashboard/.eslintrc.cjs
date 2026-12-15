module.exports = {
    root: true,
    env: {
        es2022: true,
    },
    extends: ['eslint:recommended', 'prettier'],
    parserOptions: {
        ecmaVersion: 2022,
        sourceType: 'script',
    },
    ignorePatterns: [
        'node_modules/',
        'coverage/',
    ],
    overrides: [
        {
            files: ['server.js', 'jest.config.js', 'integration/**/*.js', 'tests/**/*.js', 'tools/**/*.js'],
            env: { node: true, browser: false },
        },
        {
            files: ['tests/**/*.js'],
            env: { jest: true },
        },
        {
            files: ['public/**/*.js'],
            env: { browser: true, node: false },
            globals: {
                window: 'readonly',
                document: 'readonly',
                SQL: 'readonly',
                SmartAIEngine: 'readonly',
                localStorage: 'readonly',
                indexedDB: 'readonly',
                Blob: 'readonly',
                File: 'readonly',
                FileReader: 'readonly',
                navigator: 'readonly',
            },
        },
    ],
    rules: {
        'no-redeclare': ['error', { builtinGlobals: false }],
        'no-unused-vars': ['warn', { argsIgnorePattern: '^_', caughtErrorsIgnorePattern: '^_' }],
        'no-empty': ['error', { allowEmptyCatch: true }],
    },
};
