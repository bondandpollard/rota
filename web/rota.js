/*
 * ROTA - Staff Rota Generator: browser interface.
 * All scheduling, validation and file-format logic lives in rota-engine.js.
 * This file maintains the editable draft, renders the interface and handles
 * browser file selection, downloads and printing.
 */
'use strict';

const engine = RotaEngine;
function element(id) {
    return document.getElementById(id);
}

// The editable draft can be invalid. The report always represents the last
// successful generation, and is discarded whenever the draft changes.
let config;
let report = null;
// Track edits and import requests independently to prevent a slow file read
// from replacing newer user input or a more recent import.
let revision = 0;
let importRequest = 0;
// Apply the default rotation only until a rotation has been selected.
let rotationEdited = false;

function emptyConfig() {
    return {
        title: '',
        start: '',
        end: '',
        holidays: [],
        staff: [],
        sites: [],
        rotation: 1
    };
}

// A fictional example avoids publishing historical colleagues' names.
function sampleConfig() {
    return engine.loadConfig([
        'ROTA\t1', 'title\tExample rota', 'start\t2027-01-04', 'end\t2027-01-15',
        'rotation\t1', 'staff\tAlice Smith', 'staff\tBob Jones', 'staff\tCarol Brown',
        'site\tMain Office', 'site\tBranch Office', 'holiday\t2027-01-06',
        'visit\t1\tMON\tAM\t1', 'visit\t1\tMON\tPM\t1', 'visit\t1\tTUE\tAM\t2',
        'visit\t2\tMON\tAM\t2', 'visit\t2\tWED\tPM\t3', ''
    ].join('\n'));
}

function clearMessage() {
    element('message').hidden = true;
    element('message').textContent = '';
}

function showMessage(text, warning = false) {
    const message = element('message');
    message.textContent = text;
    message.className = warning ? 'warning' : '';
    message.hidden = false;
    message.scrollIntoView({ block: 'nearest' });
}

function invalidateReport() {
    report = null;
    element('report').replaceChildren();
    element('report').hidden = true;
    element('report-tools').hidden = true;
    element('report-status').textContent = 'No current report. Generate a rota to review or export.';
}

// Every configuration edit invalidates the generated report.
function configurationChanged() {
    ++revision;
    clearMessage();
    invalidateReport();
}

// Read one nonblank, trimmed entry per line from a multiline field.
function readNonblankLines(text) {
    return text.split(/\r?\n/).map(engine.trim).filter(line => line !== '');
}

// Convert canonical engine dates for the UK browser interface.
function displayDate(text) {
    return text === '' ? '' : text.slice(8, 10) + '-' + text.slice(5, 7) + '-' + text.slice(0, 4);
}

// Validate the input format, then delegate calendar validation to the engine.
function inputDate(text, label) {
    if (!/^\d{2}-\d{2}-\d{4}$/.test(text)) {
        throw new Error(label + ': expected DD-MM-YYYY' + (text ? ': ' + text : ''));
    }
    const iso = text.slice(6, 10) + '-' + text.slice(3, 5) + '-' + text.slice(0, 2);
    try {
        engine.parseDate(iso);
    } catch (error) {
        throw new Error(label + ': invalid date: ' + text);
    }
    return iso;
}

// Replace the whole draft only after the new configuration is available.
function replaceConfig(replacement) {
    config = {
        ...replacement,
        start: displayDate(replacement.start),
        end: displayDate(replacement.end),
        holidays: replacement.holidays.map(displayDate)
    };
    rotationEdited = config.staff.length > 0;
    configurationChanged();
    element('title').value = config.title;
    element('start').value = config.start;
    element('end').value = config.end;
    element('rotation').value = config.rotation;
    element('staff').value = config.staff.join('\n');
    element('holidays').value = config.holidays.join('\n');
    renderStaff();
    renderSites();
}

function renderStaff() {
    const reference = element('staff-reference');
    if (config.staff.length === 0) {
        reference.textContent = 'No staff entered.';
    } else {
        const staffPositions = [];
        for (let index = 0; index < config.staff.length; ++index) {
            staffPositions.push((index + 1) + ' — ' + config.staff[index]);
        }
        reference.textContent = 'Staff positions: ' + staffPositions.join(' | ');
    }
    element('rotation').max = Math.max(0, config.staff.length - 1);
}

function makeButton(text, handler, disabled = false) {
    const button = document.createElement('button');
    button.type = 'button';
    button.textContent = text;
    button.disabled = disabled;
    button.addEventListener('click', handler);
    return button;
}

function makeCell(row, text, heading = false) {
    const cell = document.createElement(heading ? 'th' : 'td');
    cell.textContent = text;
    if (heading) {
        cell.scope = 'col';
    }
    row.append(cell);
    return cell;
}

// Move the entire site object, including its weekly allocation matrix.
function moveSite(siteIndex, destinationIndex) {
    const [site] = config.sites.splice(siteIndex, 1);
    config.sites.splice(destinationIndex, 0, site);
    configurationChanged();
    renderSites();
}

function makeVisitSelect(site, dayIndex, sessionIndex, siteIndex) {
    const select = document.createElement('select');
    select.setAttribute('aria-label', 'Site ' + (siteIndex + 1) + ' ' +
        engine.days[dayIndex] + ' ' + engine.sessions[sessionIndex]);
    // Option values are one-based staff positions, not staff names.
    select.append(new Option('None', '0'));
    for (let index = 0; index < config.staff.length; ++index) {
        select.append(new Option((index + 1) + ' — ' + config.staff[index], String(index + 1)));
    }
    const position = site.visits[dayIndex][sessionIndex];
    // If the staff list has shrunk, retain the invalid position for correction.
    if (position > config.staff.length) {
        select.append(new Option(position + ' — invalid position', String(position)));
    }
    select.value = String(position);
    select.addEventListener('change', () => {
        site.visits[dayIndex][sessionIndex] = Number(select.value);
        configurationChanged();
    });
    return select;
}

// Build the name field and the site maintenance buttons.
function makeSiteControls(site, siteIndex) {
    const controls = document.createElement('div');
    controls.className = 'site-controls';
    const label = document.createElement('label');
    label.textContent = 'Site ' + (siteIndex + 1) + ' name';
    const input = document.createElement('input');
    input.type = 'text';
    input.value = site.name;
    input.addEventListener('input', () => {
        site.name = engine.trim(input.value);
        configurationChanged();
    });
    label.append(input);
    controls.append(label);
    const actions = document.createElement('div');
    actions.className = 'actions';
    actions.append(makeButton('Move up',
        () => moveSite(siteIndex, siteIndex - 1), siteIndex === 0));
    actions.append(makeButton('Move down',
        () => moveSite(siteIndex, siteIndex + 1), siteIndex === config.sites.length - 1));
    actions.append(makeButton('Delete site', () => {
        if (window.confirm('Delete ' + (site.name || 'this site') + ' and its visit allocations?')) {
            config.sites.splice(siteIndex, 1);
            configurationChanged();
            renderSites();
        }
    }, config.sites.length === 1));
    controls.append(actions);
    return controls;
}

// Build the seven-day AM/PM allocation table for one site.
function makeVisitTable(site, siteIndex) {
    const scroll = document.createElement('div');
    scroll.className = 'table-scroll';
    const table = document.createElement('table');
    table.className = 'visit-table';
    const heading = table.createTHead().insertRow();
    for (const text of ['Day', 'AM', 'PM']) {
        makeCell(heading, text, true);
    }
    const body = table.createTBody();
    for (let dayIndex = 0; dayIndex < 7; ++dayIndex) {
        const row = body.insertRow();
        const day = makeCell(row, engine.days[dayIndex], true);
        day.scope = 'row';
        for (let sessionIndex = 0; sessionIndex < 2; ++sessionIndex) {
            row.insertCell().append(makeVisitSelect(site, dayIndex, sessionIndex, siteIndex));
        }
    }
    scroll.append(table);
    return scroll;
}

// Rebuild the site controls after a change to site order or staff positions.
function renderSites() {
    const container = element('sites');
    container.replaceChildren();

    for (let siteIndex = 0; siteIndex < config.sites.length; ++siteIndex) {
        const site = config.sites[siteIndex];
        const section = document.createElement('section');
        section.className = 'site';
        section.append(makeSiteControls(site, siteIndex));
        section.append(makeVisitTable(site, siteIndex));
        container.append(section);
    }
}

// A draft may contain invalid fields. Validate only when saving/generating.
function validatedConfig() {
    const rotation = engine.parseInteger(element('rotation').value);
    engine.checkName(config.title, 'Title');
    const candidate = {
        ...config,
        rotation,
        start: inputDate(config.start, 'Start date'),
        end: inputDate(config.end, 'End date'),
        holidays: config.holidays.map(text => inputDate(text, 'Holiday'))
    };
    try {
        engine.validate(candidate);
    } catch (error) {
        // Present an out-of-period holiday in the same format as the input.
        const prefix = 'Holiday outside period: ';
        if (error.message.startsWith(prefix)) {
            throw new Error(prefix + displayDate(error.message.slice(prefix.length)));
        }
        throw error;
    }
    return candidate;
}

function renderReport(result) {
    const container = element('report');
    container.replaceChildren();
    const title = document.createElement('h2');
    title.textContent = result.title;
    const scroll = document.createElement('div');
    scroll.className = 'table-scroll';
    const table = document.createElement('table');
    const header = table.createTHead().insertRow();
    const headings = ['Date', 'Day', ...result.columns.map(column => column.label), 'Status'];
    for (const label of headings) {
        makeCell(header, label, true);
    }
    const body = table.createTBody();
    let lastWeek = -1;
    for (const record of result.rows) {
        const row = body.insertRow();
        const date = engine.parseDate(record.date);
        const week = Math.floor(engine.ordinal(date) / 7);
        if (lastWeek !== -1 && week !== lastWeek) {
            row.classList.add('week-start');
        }
        lastWeek = week;
        if (record.holiday) {
            row.classList.add('holiday');
        }
        const day = engine.days[engine.weekday(date)];
        const status = record.holiday ? 'BANK HOLIDAY' : '';
        const values = [displayDate(record.date), day, ...record.names, status];
        for (const value of values) {
            makeCell(row, value);
        }
    }
    scroll.append(table);
    container.append(title, scroll);
    container.hidden = false;
    element('report-tools').hidden = false;
    let assignments = 0;
    for (const row of result.rows) {
        for (const name of row.names) {
            if (name) {
                ++assignments;
            }
        }
    }
    element('report-status').textContent = result.rows.length + ' dated rows; ' + assignments + ' staff assignments.';
}

// Browser downloads do not write directly to a user-specified filesystem path.
function download(filename, content, mimeType) {
    filename = engine.trim(filename);
    if (!filename || /[\\/:*?"<>|\x00-\x1f\x7f]/.test(filename) || filename === '.' || filename === '..') {
        throw new Error('Enter a valid filename without a directory path.');
    }
    const blob = new Blob([content], { type: mimeType + ';charset=utf-8' });
    const url = URL.createObjectURL(blob);
    const link = document.createElement('a');
    link.href = url;
    link.download = filename;
    document.body.append(link);
    link.click();
    link.remove();
    // Allow the browser to begin the download before releasing the URL.
    setTimeout(() => URL.revokeObjectURL(url), 1000);
}

// Report validation or output errors without terminating the interface.
function attempt(action) {
    try {
        clearMessage();
        action();
    } catch (error) {
        showMessage(error.message);
    }
}

// Configuration field event handlers.
for (const field of ['title', 'start', 'end']) {
    element(field).addEventListener('input', () => {
        config[field] = engine.trim(element(field).value);
        configurationChanged();
    });
}
element('rotation').addEventListener('input', () => {
    rotationEdited = true;
    configurationChanged();
});
element('holidays').addEventListener('input', () => {
    config.holidays = readNonblankLines(element('holidays').value);
    configurationChanged();
});
element('staff').addEventListener('input', () => {
    config.staff = readNonblankLines(element('staff').value);
    if (!rotationEdited) {
        element('rotation').value = config.staff.length === 1 ? '0' : '1';
    }
    configurationChanged();
    renderStaff();
    renderSites();
});

// Replace the active configuration only after confirmation or a valid import.
element('new-config').addEventListener('click', () => {
    if (window.confirm('Replace the current configuration with a new one?')) {
        replaceConfig(emptyConfig());
        element('load-status').textContent = 'New configuration.';
    }
});
element('sample-config').addEventListener('click', () => {
    if (window.confirm('Replace the current configuration with the sample?')) {
        replaceConfig(sampleConfig());
        element('load-status').textContent = 'Sample loaded.';
    }
});
element('load-config').addEventListener('change', async event => {
    const file = event.target.files[0];
    event.target.value = '';
    if (!file) {
        return;
    }
    const request = ++importRequest;
    const startingRevision = revision;
    try {
        // Preserve a possible BOM for the engine to handle, and reject invalid UTF-8.
        const decoder = new TextDecoder('utf-8', { fatal: true, ignoreBOM: true });
        const fileBytes = await file.arrayBuffer();
        const data = decoder.decode(fileBytes);
        const replacement = engine.loadConfig(data);
        // An older asynchronous import must not overwrite a more recent edit.
        if (request !== importRequest || startingRevision !== revision) {
            return;
        }
        replaceConfig(replacement);
        element('load-status').textContent = 'Loaded ' + file.name + '.';
    } catch (error) {
        if (request === importRequest && startingRevision === revision) {
            showMessage('Cannot load configuration: ' + error.message + '. Previous configuration retained.');
        }
    }
});
element('add-site').addEventListener('click', () => {
    config.sites.push(engine.newSite(''));
    configurationChanged();
    renderSites();
    element('sites').lastElementChild.querySelector('input').focus();
});

// Report generation, export and printing.
element('generate').addEventListener('click', () => attempt(() => {
    invalidateReport();
    const candidate = validatedConfig();
    report = engine.generate(candidate);
    renderReport(report);
    const warning = engine.rotationWarning(candidate);
    if (warning) {
        showMessage('Warning: ' + warning, true);
    }
}));
element('save-config').addEventListener('click', () => attempt(() => {
    const filename = element('config-filename').value;
    const content = engine.saveConfig(validatedConfig());
    download(filename, content, 'text/tab-separated-values');
}));
element('download-text').addEventListener('click', () => attempt(() => {
    if (report) {
        download(element('text-filename').value, engine.writeText(report), 'text/plain');
    }
}));
element('download-csv').addEventListener('click', () => attempt(() => {
    if (report) {
        download(element('csv-filename').value, engine.writeCsv(report), 'text/csv');
    }
}));
element('print-report').addEventListener('click', () => {
    if (report) {
        window.print();
    }
});
replaceConfig(emptyConfig());
