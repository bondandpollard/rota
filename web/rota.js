/* ROTA browser interface. All scheduling and file-format logic lives in rota-engine.js. */
'use strict';

const engine = RotaEngine;
const element = id => document.getElementById(id);
let config;
let report = null;
let revision = 0;
let importRequest = 0;
let rotationEdited = false;

function emptyConfig() {
    return { title: '', start: '', end: '', holidays: [], staff: [], sites: [], rotation: 1 };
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

function changed() {
    ++revision;
    clearMessage();
    invalidateReport();
}

function lines(text) {
    return text.split(/\r?\n/).map(engine.trim).filter(line => line !== '');
}

// Replace the whole draft only after the new configuration is available.
function replaceConfig(replacement) {
    config = replacement;
    rotationEdited = config.staff.length > 0;
    changed();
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
    reference.textContent = config.staff.length ? 'Staff positions: ' +
        config.staff.map((name, index) => (index + 1) + ' — ' + name).join(' | ') : 'No staff entered.';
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

function moveSite(index, destination) {
    const [site] = config.sites.splice(index, 1);
    config.sites.splice(destination, 0, site);
    changed();
    renderSites();
}

function makeVisitSelect(site, dayIndex, sessionIndex, siteIndex) {
    const select = document.createElement('select');
    select.setAttribute('aria-label', 'Site ' + (siteIndex + 1) + ' ' +
        engine.days[dayIndex] + ' ' + engine.sessions[sessionIndex]);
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
        changed();
    });
    return select;
}

function renderSites() {
    const container = element('sites');
    container.replaceChildren();
    for (let index = 0; index < config.sites.length; ++index) {
        const site = config.sites[index];
        const section = document.createElement('section');
        section.className = 'site';
        const controls = document.createElement('div');
        controls.className = 'site-controls';
        const label = document.createElement('label');
        label.textContent = 'Site ' + (index + 1) + ' name';
        const input = document.createElement('input');
        input.type = 'text';
        input.value = site.name;
        input.addEventListener('input', () => {
            site.name = engine.trim(input.value);
            changed();
        });
        label.append(input);
        controls.append(label);
        const actions = document.createElement('div');
        actions.className = 'actions';
        actions.append(makeButton('Move up', () => moveSite(index, index - 1), index === 0));
        actions.append(makeButton('Move down', () => moveSite(index, index + 1), index === config.sites.length - 1));
        actions.append(makeButton('Delete site', () => {
            if (window.confirm('Delete ' + (site.name || 'this site') + ' and its visit allocations?')) {
                config.sites.splice(index, 1);
                changed();
                renderSites();
            }
        }, config.sites.length === 1));
        controls.append(actions);
        section.append(controls);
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
                row.insertCell().append(makeVisitSelect(site, dayIndex, sessionIndex, index));
            }
        }
        scroll.append(table);
        section.append(scroll);
        container.append(section);
    }
}

// A draft may contain invalid fields. Validate only when saving/generating.
function validatedConfig() {
    const rotation = engine.parseInteger(element('rotation').value);
    const candidate = { ...config, rotation };
    engine.validate(candidate);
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
    for (const label of ['Date', 'Day', ...result.columns.map(column => column.label), 'Status']) {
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
        for (const value of [record.date, engine.days[engine.weekday(date)], ...record.names,
                             record.holiday ? 'BANK HOLIDAY' : '']) {
            makeCell(row, value);
        }
    }
    scroll.append(table);
    container.append(title, scroll);
    container.hidden = false;
    element('report-tools').hidden = false;
    const assignments = result.rows.reduce((count, row) => count + row.names.filter(Boolean).length, 0);
    element('report-status').textContent = result.rows.length + ' dated rows; ' + assignments + ' staff assignments.';
}

// Browser downloads do not write directly to a user-specified filesystem path.
function download(filename, content, mimeType) {
    filename = engine.trim(filename);
    if (!filename || /[\\/:*?"<>|\x00-\x1f\x7f]/.test(filename) || filename === '.' || filename === '..') {
        throw new Error('Enter a valid filename without a directory path.');
    }
    const url = URL.createObjectURL(new Blob([content], { type: mimeType + ';charset=utf-8' }));
    const link = document.createElement('a');
    link.href = url;
    link.download = filename;
    document.body.append(link);
    link.click();
    link.remove();
    // Allow the browser to begin the download before releasing the URL.
    setTimeout(() => URL.revokeObjectURL(url), 1000);
}

function attempt(action) {
    try {
        clearMessage();
        action();
    } catch (error) {
        showMessage(error.message);
    }
}

for (const field of ['title', 'start', 'end']) {
    element(field).addEventListener('input', () => {
        config[field] = engine.trim(element(field).value);
        changed();
    });
}
element('rotation').addEventListener('input', () => {
    rotationEdited = true;
    changed();
});
element('holidays').addEventListener('input', () => {
    config.holidays = lines(element('holidays').value);
    changed();
});
element('staff').addEventListener('input', () => {
    config.staff = lines(element('staff').value);
    if (!rotationEdited) {
        element('rotation').value = config.staff.length === 1 ? '0' : '1';
    }
    changed();
    renderStaff();
    renderSites();
});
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
        const data = new TextDecoder('utf-8', { fatal: true, ignoreBOM: true }).decode(await file.arrayBuffer());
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
    changed();
    renderSites();
    element('sites').lastElementChild.querySelector('input').focus();
});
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
    download(element('config-filename').value, engine.saveConfig(validatedConfig()), 'text/tab-separated-values');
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
