# ROTA — Functional Specification

**Author:** Ian Bond / Bond & Pollard  
**Version:** 1.1 — clarify holiday and staff absence management  
**Date:** 9 December 2026  
**Documentation reviewed:** 13 December 2026

## 1. Purpose and scope

ROTA generates staff rotas for organisations providing services at one or more sites. The application allocates named staff to recurring morning (AM) and afternoon (PM) sessions over a specified period, rotating duties between weeks and excluding designated bank holidays and organisation-wide closure dates.

ROTA is a modernisation of the original 1987 Manchester Polytechnic application. The original PRIMOS source and restored Free Pascal version remain unchanged. This specification applies to both new implementations:

- A standalone C++ console application.
- A JavaScript web application, running in a browser without installation or registration.

Both implementations must produce the same logical results for the same configuration. The initial release is a deterministic rota generator, not a workforce management or constraint optimisation system. It produces a planned schedule; individual staff holidays, sickness and other absences are managed separately through manual amendments to exported reports (see section 5).

Both modern implementations are complete for the agreed scope. Manual acceptance testing was performed before the final readability refactoring. On 8 December 2026, all 23 C++ regression tests, 16 JavaScript engine regression tests and five browser regression tests passed on Windows after refactoring (44 tests in total). This specification is their shared functional baseline. The accepted browser implementation is committed in the public GitHub repository, with GitHub Pages enabled. The Bond & Pollard website integration was reported complete by the developer; separate deployed-site acceptance results have not been recorded. The expanded browser regression suite for the later UK date-presentation enhancement has not yet been confirmed.

## 2. Input and configuration

| ID | Requirement | Description |
|---|---|---|
| CFG-01 | Period | Report title, inclusive start date and end date. |
| CFG-02 | Bank holidays and closure dates | Zero or more operator-supplied dates on which all visits are suppressed across all sites. Do not use these dates to record individual staff absences. |
| CFG-03 | Staff | One or more named staff members, in their initial rotation order. |
| CFG-04 | Sites | One or more named sites, in the desired report column order. Rename and reorder existing sites without losing visits; add sites with no visits; require confirmation before deleting sites and their visits. |
| CFG-05 | Weekly requirements | For each site, weekday and session, specify either no visit or a visit assigned to a staff position. AM and PM are independent. |
| CFG-06 | Rotation | Specify the number of positions by which the staff list rotates to the left each week. Default: one position, or zero for a single member of staff. |
| CFG-07 | Maintenance | Enter a new configuration or amend any part of an existing configuration without re-entering unchanged parameters. |
| CFG-08 | Persistence | Save and reload all parameters in a human-readable text configuration file. Both implementations must support the same format. A successful reload replaces the entire configuration and invalidates any previous generated report; regenerate from the loaded settings. |

Dates use `YYYY-MM-DD` in stored data. The interface may present dates in a more familiar local format. Staff and site names and report titles must support variable-length text, including spaces and punctuation. There are no inherited limits of 20 staff, 10 sites or eight holidays.

The shared configuration format is tab-separated text (TSV), identified by the header `ROTA` followed by a tab and format version `1`. The format is defined in the [C++ Technical Specification](../cpp/TECHNICAL_SPECIFICATION.md) and is shared by both implementations. Interface layouts are defined in the respective technical specifications. Saving a configuration preserves the initial staff order, not the rotated order at the end of a generated rota.

## 3. Processing rules

### 3.1 Calendar

| ID | Requirement |
|---|---|
| CAL-01 | Use Gregorian calendar dates with four-digit years (0001–9999), including the correct leap-year rule: divisible by four, except century years not divisible by 400. |
| CAL-02 | Support inclusive date ranges, including single-day periods and periods spanning months or years. |
| CAL-03 | Process dates in chronological order and calculate the correct weekday for every date. |
| CAL-04 | Support recurring AM and PM visits on any day of the week. The historical configuration uses Monday to Friday only. |
| CAL-05 | Suppress every assignment on a specified bank holiday or organisation-wide closure date and identify that date in the report. These dates do not alter the weekly allocation pattern or rotation schedule. |

### 3.2 Allocation and rotation

**ROT-01 — Weekly allocation pattern.** Each required site/session is associated with a numbered position in the ordered staff list (1 to the number of staff). The operator defines the recurring allocation pattern rather than hardcoding it in the program. The application automatically resolves those positions to staff names for each date.

**ROT-02 — Independent sessions.** The same person may cover both AM and PM at a site, or different people may cover each session. One person must not be assigned to more than one site in the same session on the same date.

**ROT-03 — Weekly rotation.** The first date uses the initial staff order. Rotate the list on every subsequent Monday within the period, even if that Monday is a holiday. The configured weekly pattern remains unchanged. A midweek start uses the initial order until the next Monday.

For example, with eight staff and a left rotation of five:

```text
Week 1: A B C D E F G H
Week 2: F G H A B C D E
Week 3: C D E F G H A B
```

**ROT-04 — Fair rotation.** By default, a one-position rotation ensures every staff member occupies each position once in a complete rotation cycle. This distributes the recurring pattern over complete cycles, but does not guarantee equal workloads in short periods or when holidays intervene. For a custom rotation step that does not visit every position, warn the operator when generating the rota, without preventing generation. A zero step deliberately disables rotation and does not produce an incomplete-cycle warning.

**ROT-05 — Repeatability.** Generating a rota repeatedly from the same configuration must give identical results. The application must not change the saved staff order or allocation pattern during generation.

### 3.3 Historical configuration

The original Manchester Polytechnic pattern can be represented without special-case site logic. Each number below identifies a staff position; `—` means no visit.

| Site/session | Mon | Tue | Wed | Thu | Fri |
|---|---:|---:|---:|---:|---:|
| JDX AM | 1 | 2 | 3 | 4 | 5 |
| JDX PM | 1 | 2 | 3 | 4 | 5 |
| AYT AM | — | 1 | — | 1 | — |
| HOL PM | — | 3 | — | 3 | — |
| DID PM | — | — | 2 | — | — |
| GAS PM | — | — | 4 | — | — |

Both historical fixtures use eight staff, a weekly left rotation of five, no weekend visits and no designated holidays. The original five-staff rotation (last member moves to the front) can be reproduced by selecting a left rotation of four.

## 4. Validation and error handling

| ID | Requirement |
|---|---|
| VAL-01 | Reject invalid dates, including impossible leap dates, and an end date earlier than the start date. Reject holiday dates outside the period. |
| VAL-02 | Reject missing or blank titles, staff names and site names; reject duplicate staff or site names within their respective lists (after trimming surrounding ASCII spaces and comparing ASCII letters case-insensitively; non-ASCII characters are preserved without case folding). Reject ASCII control characters (including DEL) in titles and names. |
| VAL-03 | Reject invalid staff positions, duplicate site/day/session entries, unrecognised session or weekday values and configurations that assign a position to multiple sites in the same session. |
| VAL-04 | Reject non-integer rotation steps or steps outside zero to the number of staff minus one. For a nonzero step, report an incomplete rotation cycle as a warning, not a fatal error. Do not warn for a deliberately selected zero step. |
| VAL-05 | Reject an empty allocation pattern and any configuration with no staff or sites. Treat repeated holiday dates as one date. |
| VAL-06 | Validate loaded configurations using the same rules as interactive entry. Missing, unreadable or malformed files must produce a meaningful error. A failed load must not replace the previous valid configuration. |
| VAL-07 | Explain validation errors and allow correction. Do not generate a partial rota from invalid input, silently truncate names or silently overwrite saved files. Report file/output errors clearly. |

## 5. Output

**OUT-01 — Rota report.** Produce a titled, readable report with dates, weekdays and staff assignments in site order. Each site has an AM and/or PM column if that session is used anywhere in the weekly pattern. Column widths must accommodate headings and staff names without truncation. Omit columns for sessions with no configured visits anywhere in the weekly pattern; unassigned cells in active columns remain blank. Both plain-text reports estimate display width using Unicode code points; alignment of wide or combining characters may vary with the text viewer.

Include every Monday–Friday within the period, any weekend day with a configured visit, and any explicitly designated holiday. Display all designated bank holidays and closure dates as `BANK HOLIDAY`, without assignments. Group or separate weeks clearly. The first and last dates must be handled correctly even when a period starts or ends midweek. The modern report need not reproduce historical printer control codes or exact typography.

**OUT-02 — CSV export.** Produce a machine-readable CSV file with an ISO date column, one column for each active site/session in the same order as the report (AM before PM), and a holiday/status column. Use `<site>_AM` and `<site>_PM` as assignment column headings. Preserve blank cells and escape commas, quotes and other special characters correctly. Historical CSV files have no status column; compare assignment columns independently of this additional field.

**OUT-03 — Review and export.** Allow the operator to view the generated report and save text and CSV output using chosen filenames. The web implementation must also provide a printable view and downloadable files. In the console application, ROTA controls file destinations and overwrite protection; in the web application, the browser manages download locations and duplicate filenames. No PRIMOS or RUNOFF utilities are required.

**Manual amendments — operational procedure.** After generating a rota, the administrator may amend a separate copy of the exported text report or CSV file to accommodate individual staff holidays, sickness and other absences. The administrator may substitute an available member of staff, reschedule a visit or clear the affected assignment if the visit is cancelled. The administrator is responsible for checking availability, avoiding conflicting assignments and ensuring appropriate cover. These amendments are made outside ROTA, are not validated by the application and do not update the saved TSV configuration. Retain the amended report separately: regenerating from the same configuration reproduces the original planned schedule, not the manual amendments.

## 6. Implementation constraints

- Keep scheduling and validation logic separate from user interface and file-handling code.
- C++: standard libraries, standalone executable, no external runtime services or database.
- Web: HTML, CSS and JavaScript, responsive desktop/mobile interface, client-side processing. Do not transmit configuration or staff data to a server.
- Share configuration formats, business rules and regression datasets between both implementations.
- No modifications to the original or restored Pascal source. No Oracle APEX, native mobile application, staff availability/leave management, arbitrary shift times, payroll integration, multi-user accounts, in-application manual assignment overrides or automatic optimisation in this release.

## 7. Acceptance tests

The historical inputs are reconstructed from the surviving reports, not original saved configuration files. Equivalent TSV configuration fixtures are provided under `test/cpp-test/`; keep the existing historical input and expected files unchanged.

| Test | Expected result |
|---|---|
| Summer 1987, 27 April–10 July | 55 dated rows; 176 nonblank half-day assignments; all six assignment columns and their blank cells match the [historical CSV](../original-PRIMOS/output/summer_1987_expected.csv). |
| Spring 1988, 11 January–25 March | 55 dated rows; 176 nonblank assignments; all six columns match the [historical CSV](../original-PRIMOS/output/spring_1988_expected.csv), including 29 February. |
| Gregorian leap years | 29 February 2000 and 2028 accepted; 29 February 1900 and 2100 rejected. |
| Invalid date and reversed period | 31 April rejected; end before start rejected; no partial rota. |
| Single-day, midweek and cross-year periods | Correct inclusive dates, weekdays and rotation boundaries. |
| Holiday on a Monday | No assignment; holiday shown; rotation still takes place. |
| Weekend visits and holidays | Only configured weekend dates or designated weekend holidays appear. |
| Mixed AM/PM requirements | Only required sessions allocated; different staff can cover AM and PM. |
| Conflicting/invalid allocation | Duplicate same-session assignment or nonexistent staff position rejected. |
| Additional sites and longer names | No hardcoded five-site mapping, no truncation and no column misalignment. |
| Rotation | Default step visits all positions; historical five-position and four-position rotations reproduce the required sequence; non-coprime step produces a warning. |
| Save and reload | All settings and staff order preserved; identical logical report on regeneration. |
| Invalid configuration file | Meaningful error; previous configuration retained. |
| Text and CSV exports | Correct headings, dates, assignments, blank cells, holiday flags and quoting. |
| Cross-implementation test | C++ and JavaScript give identical logical results for each valid shared configuration and consistently reject invalid configurations. |

### 7.1 Acceptance and regression results — 8 December 2026

| Suite | Test script | Final Windows result |
|---|---|---|
| C++ | [`test_rota.py`](../test/cpp-test/test_rota.py) | 23/23 passed |
| JavaScript engine | [`test_engine.py`](../test/web-test/test_engine.py) | 16/16 passed |
| Browser interface | [`test_browser.py`](../test/web-test/test_browser.py) | 5/5 passed |
| **Total** | | **44/44 passed** |

Both historical cases passed in the modern implementations: 55 dated rows, 176 populated and 154 blank assignment cells per case. The engine regression suite compares complete text and CSV output with the compiled C++ reference for valid test configurations, checks invalid-input rejection and rotation warnings, and tests configuration round trips between implementations. The independent historical and calendar expectations supplement the cross-implementation comparisons.

Manual acceptance testing covered configuration maintenance, site operations, rotation, generation and export. Browser testing also covered mobile-width presentation, print behaviour, configuration import/export, failed imports and report downloads. The developer confirmed all automated tests passed after the final readability refactoring. The full manual acceptance sequence was not repeated after refactoring.

These results apply to local execution and the local browser test server before the UK date-presentation enhancement. The current browser suite includes a sixth test for UK dates and ISO exports; its execution result has not been recorded. Record separate acceptance checks for the [website application](https://www.bondpollard.co.uk/applications/rota/index.html) and [GitHub Pages version](https://bondandpollard.github.io/rota/web/), including configuration import/export, report downloads, printing and responsive layout.

## 8. Technical specifications

Implementation details are documented separately:

- [C++ Technical Specification](../cpp/TECHNICAL_SPECIFICATION.md) — C++ structures, functions, console interface, configuration and report file formats.
- [Web Technical Specification](../web/TECHNICAL_SPECIFICATION.md) — JavaScript structures, functions, browser interface and deployment on the Bond & Pollard website and GitHub Pages.

These documents must implement the same functional rules; changes to shared behaviour must be reflected in this specification and the regression tests.
