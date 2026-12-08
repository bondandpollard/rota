/*
 * ROTA - Staff Rota Generator
 * JavaScript scheduling engine, based on the tested C++ implementation.
 * Original application: Ian Bond, Manchester Polytechnic, 1987.
 * Modern implementation: December 2026, with AI assistance.
 * No DOM, network, storage or third-party library dependencies.
 */
'use strict';

const RotaEngine = (() => {
    const days = Object.freeze(['MON', 'TUE', 'WED', 'THU', 'FRI', 'SAT', 'SUN']);
    const sessions = Object.freeze(['AM', 'PM']);

    // Match the C++ rules: trim ASCII spaces and fold ASCII letters only.
    function trim(text) {
        return text.replace(/^ +| +$/g, '');
    }

    function toLowerAscii(text) {
        return text.replace(/[A-Z]/g, character => character.toLowerCase());
    }

    // Match the signed 32-bit integer range used by the C++ implementation.
    function parseInteger(text) {
        // C++ from_chars accepts a minus sign but not a plus sign.
        if (!/^-?[0-9]+$/.test(text) || /[\r\n]/.test(text)) {
            throw new Error('Expected an integer: ' + text);
        }
        const value = Number(text);
        if (!Number.isInteger(value) || value < -2147483648 || value > 2147483647) {
            throw new Error('Expected an integer: ' + text);
        }
        // Normalise JavaScript negative zero to ordinary zero.
        return value === 0 ? 0 : value;
    }

    // Century years are leap years only when divisible by 400.
    function leap(year) {
        return year % 4 === 0 && (year % 100 !== 0 || year % 400 === 0);
    }

    function monthDays(year, month) {
        const lengths = [31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31];
        if (month === 2 && leap(year)) {
            return 29;
        }
        return lengths[month - 1];
    }

    function parseDate(text) {
        if (typeof text !== 'string' || text.length !== 10 || !/^\d{4}-\d{2}-\d{2}$/.test(text)) {
            throw new Error('Expected YYYY-MM-DD: ' + text);
        }
        const year = Number(text.slice(0, 4));
        const month = Number(text.slice(5, 7));
        const day = Number(text.slice(8, 10));
        if (year < 1 || year > 9999 || month < 1 || month > 12 ||
            day < 1 || day > monthDays(year, month)) {
            throw new Error('Invalid date: ' + text);
        }
        return { year, month, day };
    }

    function formatDate(date) {
        return String(date.year).padStart(4, '0') + '-' +
               String(date.month).padStart(2, '0') + '-' +
               String(date.day).padStart(2, '0');
    }

    // Days elapsed since Monday 0001-01-01. No local time or time zones.
    function ordinal(date) {
        const completedYears = date.year - 1;
        // Count leap days in the completed years, then add completed months.
        const leapDays = Math.floor(completedYears / 4) -
                         Math.floor(completedYears / 100) +
                         Math.floor(completedYears / 400);
        let elapsedDays = 365 * completedYears + leapDays;
        for (let month = 1; month < date.month; ++month) {
            elapsedDays += monthDays(date.year, month);
        }
        return elapsedDays + date.day - 1;
    }

    // Monday = 0, Sunday = 6.
    function weekday(date) {
        return ordinal(date) % 7;
    }

    // Return a new date without modifying the supplied date object.
    function nextDate(date) {
        let { year, month, day } = date;
        ++day;
        if (day > monthDays(year, month)) {
            day = 1;
            ++month;
            if (month > 12) {
                month = 1;
                ++year;
            }
        }
        return { year, month, day };
    }

    // Every day has its own independent pair of AM and PM allocations.
    function newSite(name) {
        const visits = [];
        for (let dayIndex = 0; dayIndex < 7; ++dayIndex) {
            visits.push([0, 0]);
        }
        return { name, visits };
    }

    function checkName(name, kind) {
        if (typeof name !== 'string' || trim(name) === '') {
            throw new Error(kind + ' must not be blank');
        }
        if (/[\x00-\x1f\x7f]/.test(name)) {
            throw new Error(kind + ' contains a control character');
        }
    }

    // Preserve original spelling; compare only the normalised names.
    function checkUniqueNames(names, kind) {
        const seen = new Set();
        for (const name of names) {
            checkName(name, kind + ' name');
            const key = toLowerAscii(trim(name));
            if (seen.has(key)) {
                throw new Error('Duplicate ' + kind.toLowerCase() + ' name: ' + name);
            }
            seen.add(key);
        }
    }

    // Configuration dates are canonical ISO strings, so lexical order
    // equals chronological order. Validate dates before comparing them.
    function validate(config) {
        checkName(config.title, 'Title');
        parseDate(config.start);
        parseDate(config.end);
        if (config.end < config.start) {
            throw new Error('Invalid period: end must not precede start');
        }
        for (const holiday of config.holidays) {
            parseDate(holiday);
            if (holiday < config.start || holiday > config.end) {
                throw new Error('Holiday outside period: ' + holiday);
            }
        }
        if (config.staff.length === 0 || config.sites.length === 0) {
            throw new Error('At least one staff member and site are required');
        }
        checkUniqueNames(config.staff, 'Staff');
        checkUniqueNames(config.sites.map(site => site.name), 'Site');
        if (!Number.isInteger(config.rotation) || config.rotation < 0 ||
            config.rotation >= config.staff.length) {
            throw new Error('Rotation must be between zero and staff count minus one');
        }
        // Check conflicts separately for each day and session. A staff
        // position may be used only once in a session, across all sites.
        let hasVisit = false;
        for (let dayIndex = 0; dayIndex < 7; ++dayIndex) {
            for (let sessionIndex = 0; sessionIndex < 2; ++sessionIndex) {
                const occupied = new Set();
                for (const site of config.sites) {
                    const position = site.visits[dayIndex][sessionIndex];
                    if (!Number.isInteger(position) || position < 0 || position > config.staff.length) {
                        throw new Error('Invalid staff position at ' + site.name + ' ' +
                                        days[dayIndex] + ' ' + sessions[sessionIndex]);
                    }
                    if (position !== 0) {
                        hasVisit = true;
                        if (occupied.has(position)) {
                            throw new Error('Conflicting assignment: position ' + position +
                                            ' on ' + days[dayIndex] + ' ' + sessions[sessionIndex]);
                        }
                        occupied.add(position);
                    }
                }
            }
        }
        if (!hasVisit) {
            throw new Error('At least one visit is required');
        }
    }

    // Euclidean algorithm for the greatest common divisor.
    function gcd(first, second) {
        while (second !== 0) {
            const remainder = first % second;
            first = second;
            second = remainder;
        }
        return first;
    }

    // A nonzero step must be coprime with the staff count for a full cycle.
    // Zero is intentional: it disables rotation without a warning.
    function rotationWarning(config) {
        if (config.rotation > 0 && gcd(config.staff.length, config.rotation) > 1) {
            return 'Rotation does not visit every staff position in a complete cycle.';
        }
        return '';
    }

    // Parse into a new object. The caller replaces its draft only on success.
    function loadConfig(text) {
        const lines = text.split('\n').map(line => line.replace(/\r$/, ''));
        if (lines[0].replace(/^\uFEFF/, '') !== 'ROTA\t1') {
            throw new Error('Invalid configuration header');
        }
        const config = {
            title: '',
            start: '',
            end: '',
            holidays: [],
            staff: [],
            sites: [],
            rotation: 1
        };
        const requiredFieldsSeen = new Set();
        // Defer visit resolution until all site records have been read.
        const visits = [];
        const holidays = new Set();
        for (let index = 1; index < lines.length; ++index) {
            const line = lines[index];
            if (line === '') {
                continue;
            }
            const fields = line.split('\t');
            const key = fields[0];
            try {
                if (key === 'visit') {
                    if (fields.length !== 5) {
                        throw new Error('visit requires four fields');
                    }
                    const siteNumber = parseInteger(fields[1]);
                    const staffPosition = parseInteger(fields[4]);
                    if (siteNumber <= 0 || staffPosition <= 0) {
                        throw new Error('Visit indices must be positive');
                    }
                    const dayIndex = days.indexOf(fields[2]);
                    const sessionIndex = sessions.indexOf(fields[3]);
                    if (dayIndex === -1) {
                        throw new Error('Invalid weekday: ' + fields[2]);
                    }
                    if (sessionIndex === -1) {
                        throw new Error('Invalid session: ' + fields[3]);
                    }
                    visits.push({
                        siteNumber,
                        dayIndex,
                        sessionIndex,
                        staffPosition,
                        lineNumber: index + 1
                    });
                } else {
                    if (fields.length !== 2) {
                        throw new Error('Expected one value for ' + key);
                    }
                    const value = trim(fields[1]);
                    if (['title', 'start', 'end', 'rotation'].includes(key)) {
                        if (requiredFieldsSeen.has(key)) {
                            throw new Error('Repeated field: ' + key);
                        }
                        requiredFieldsSeen.add(key);
                        if (key === 'rotation') {
                            config.rotation = parseInteger(value);
                        } else {
                            if (key !== 'title') {
                                parseDate(value);
                            }
                            config[key] = value;
                        }
                    } else if (key === 'staff') {
                        config.staff.push(value);
                    } else if (key === 'site') {
                        config.sites.push(newSite(value));
                    } else if (key === 'holiday') {
                        parseDate(value);
                        holidays.add(value);
                    } else {
                        throw new Error('Unknown record: ' + key);
                    }
                }
            } catch (error) {
                throw new Error('Line ' + (index + 1) + ': ' + error.message);
            }
        }
        if (requiredFieldsSeen.size !== 4) {
            throw new Error('Missing header, title, start, end or rotation');
        }
        config.holidays = Array.from(holidays).sort();
        // Resolve visits after every site has been read, regardless of record order.
        for (const visit of visits) {
            const site = config.sites[visit.siteNumber - 1];
            if (!site) {
                throw new Error('Line ' + visit.lineNumber + ': Invalid site index');
            }
            if (site.visits[visit.dayIndex][visit.sessionIndex] !== 0) {
                throw new Error('Line ' + visit.lineNumber + ': Duplicate visit');
            }
            site.visits[visit.dayIndex][visit.sessionIndex] = visit.staffPosition;
        }
        validate(config);
        return config;
    }

    // Save the initial staff order, not the rotated order of any report.
    function saveConfig(config) {
        validate(config);
        const records = [
            'ROTA\t1',
            'title\t' + config.title,
            'start\t' + config.start,
            'end\t' + config.end,
            'rotation\t' + config.rotation
        ];
        for (const name of config.staff) {
            records.push('staff\t' + name);
        }
        for (const site of config.sites) {
            records.push('site\t' + site.name);
        }
        for (const holiday of Array.from(new Set(config.holidays)).sort()) {
            records.push('holiday\t' + holiday);
        }
        for (let siteIndex = 0; siteIndex < config.sites.length; ++siteIndex) {
            for (let dayIndex = 0; dayIndex < 7; ++dayIndex) {
                for (let sessionIndex = 0; sessionIndex < 2; ++sessionIndex) {
                    const position = config.sites[siteIndex].visits[dayIndex][sessionIndex];
                    if (position !== 0) {
                        records.push(['visit', siteIndex + 1, days[dayIndex],
                                      sessions[sessionIndex], position].join('\t'));
                    }
                }
            }
        }
        return records.join('\n') + '\n';
    }

    // Resolve staff positions into report rows without modifying config.
    function generate(config) {
        validate(config);
        const report = { title: config.title, columns: [], rows: [] };

        // Include only sessions used in the weekly pattern, in site order.
        for (let siteIndex = 0; siteIndex < config.sites.length; ++siteIndex) {
            const site = config.sites[siteIndex];
            for (let sessionIndex = 0; sessionIndex < 2; ++sessionIndex) {
                if (site.visits.some(day => day[sessionIndex] !== 0)) {
                    report.columns.push({
                        site: siteIndex,
                        session: sessionIndex,
                        label: site.name + '_' + sessions[sessionIndex]
                    });
                }
            }
        }
        const holidays = new Set(config.holidays);
        let staffOffset = 0;
        for (let date = parseDate(config.start); ; date = nextDate(date)) {
            const dateText = formatDate(date);
            const dayIndex = weekday(date);
            // Rotate on subsequent Mondays, including Monday holidays.
            if (dayIndex === 0 && dateText !== config.start) {
                staffOffset = (staffOffset + config.rotation) % config.staff.length;
            }
            const holiday = holidays.has(dateText);
            const row = { date: dateText, holiday, names: [] };
            let hasVisit = false;
            for (const column of report.columns) {
                const staffPosition = config.sites[column.site].visits[dayIndex][column.session];
                let name = '';
                if (staffPosition !== 0) {
                    hasVisit = true;
                    if (!holiday) {
                        // Convert the one-based position to a zero-based index,
                        // then apply the weekly rotation with wraparound.
                        const staffIndex = (staffOffset + staffPosition - 1) % config.staff.length;
                        name = config.staff[staffIndex];
                    }
                }
                row.names.push(name);
            }
            // Include all weekdays, plus weekends with visits or holidays.
            if (dayIndex < 5 || hasVisit || holiday) {
                report.rows.push(row);
            }
            // The last date is inclusive, including 9999-12-31.
            if (dateText === config.end) {
                break;
            }
        }
        return report;
    }

    // CSV fields containing delimiters or quotes must be quoted.
    function csvField(text) {
        if (/[,"\r\n]/.test(text)) {
            return '"' + text.replace(/"/g, '""') + '"';
        }
        return text;
    }

    function writeCsv(report) {
        const headings = ['date', ...report.columns.map(column => column.label), 'status'];
        const lines = [headings.map(csvField).join(',')];

        for (const row of report.rows) {
            const status = row.holiday ? 'BANK HOLIDAY' : '';
            const fields = [row.date, ...row.names, status];
            lines.push(fields.map(csvField).join(','));
        }
        return lines.join('\n') + '\n';
    }

    // Count Unicode code points to match the C++ UTF-8 width approximation.
    function width(text) {
        return Array.from(text).length;
    }

    function pad(text, columnWidth) {
        return text + ' '.repeat(columnWidth - width(text));
    }

    function writeText(report) {
        // Size each column to fit its heading and longest assigned name.
        const widths = report.columns.map(column => width(column.label));
        for (const row of report.rows) {
            for (let index = 0; index < widths.length; ++index) {
                widths[index] = Math.max(widths[index], width(row.names[index]));
            }
        }
        const dateHeading = 'Date        Day  ';
        const holidayLabel = 'BANK HOLIDAY';
        let length = dateHeading.length + holidayLabel.length;
        for (const columnWidth of widths) {
            length += columnWidth + 2;
        }
        const separator = '-'.repeat(length);
        let heading = dateHeading;
        for (let index = 0; index < widths.length; ++index) {
            heading += pad(report.columns[index].label, widths[index]) + '  ';
        }
        const lines = [report.title, '', heading + 'Status', separator];
        // Insert a separator whenever the report crosses a Monday boundary.
        let lastWeek = -1;
        for (const row of report.rows) {
            const date = parseDate(row.date);
            const week = Math.floor(ordinal(date) / 7);
            if (lastWeek !== -1 && week !== lastWeek) {
                lines.push(separator);
            }
            lastWeek = week;
            let line = row.date + '  ' + days[weekday(date)] + '  ';
            for (let index = 0; index < widths.length; ++index) {
                line += pad(row.names[index], widths[index]) + '  ';
            }
            lines.push(line + (row.holiday ? holidayLabel : ''));
        }
        return lines.join('\n') + '\n';
    }

    // Public interface shared by the browser and Node.js test adapter.
    return Object.freeze({
        days, sessions,
        trim, toLowerAscii, parseInteger,
        parseDate, formatDate, ordinal, weekday, nextDate,
        newSite, checkName, validate, rotationWarning,
        loadConfig, saveConfig, generate, writeText, writeCsv
    });
})();

// Node.js regression tests use the same engine as the browser.
if (typeof module !== 'undefined' && module.exports) {
    module.exports = RotaEngine;
}
