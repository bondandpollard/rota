/* Test adapter only: invoke the same JavaScript engine that runs in the browser. */
'use strict';
const fs = require('node:fs');
const engine = require('../../web/rota-engine.js');
try {
    const config = engine.loadConfig(fs.readFileSync(0, 'utf8'));
    const report = engine.generate(config);
    process.stdout.write(JSON.stringify({
        text: engine.writeText(report), csv: engine.writeCsv(report),
        configuration: engine.saveConfig(config), warning: engine.rotationWarning(config)
    }));
} catch (error) {
    console.error('Error: ' + error.message);
    process.exitCode = 1;
}
