# ROTA — C++ Technical Specification

**Version:** 1.1 — clarify holiday handling and manual report amendments  
**Date:** 9 December 2026  
**Documentation reviewed:** 13 December 2026  
**Functional requirements:** [FUNCTIONAL_SPECIFICATION.md](../documents/FUNCTIONAL_SPECIFICATION.md)

## 1. Implementation

A standalone C++17 console application in `cpp/rota.cpp`, using only standard libraries. Compile with GCC/MinGW (or another C++17 compiler) from the repository root. For Windows using Git Bash:

```bash
g++ -std=c++17 -Wall -Wextra -pedantic cpp/rota.cpp -o cpp/rota.exe
./cpp/rota.exe
```

In Windows Command Prompt, run `cpp\rota.exe` instead of `./cpp/rota.exe`.

The original PRIMOS and Free Pascal implementations remain unchanged. Keep the calendar, validation, scheduling, serialisation, reporting and console functions separate within one source file. Split into compilation units only if warranted later.

## 2. Data model

| Type | Contents |
|---|---|
| `Date` | Year, month, day; Gregorian validation, ISO format and day ordinal. |
| `Site` | Name and a seven-day by two-session matrix of staff positions. Zero = no assignment. |
| `Config` | Title, start/end dates, holiday set, ordered staff and sites, weekly left rotation step. |
| `Column` | Zero-based site index, AM/PM session index and report column label. |
| `Row` | Date, holiday flag and resolved staff names in active column order. |
| `Report` | Title, active columns and generated rows. |

Staff positions are one-based; site indices in the configuration file are one-based. Internal arrays use zero-based indices. Monday = 0, Sunday = 6; AM = 0, PM = 1.

## 3. Configuration file (shared with the web implementation)

Use UTF-8 plain text, tab-separated fields (TSV), one record per line. LF and CRLF are accepted. An optional UTF-8 BOM is accepted. The first line is `ROTA<TAB>1`. The following record types are supported (the spacing in this example represents actual tab characters):

```text
ROTA	1
title	Example rota
start	2027-01-04
end	2027-01-08
rotation	1
staff	Alice Smith
staff	Bob Jones
site	Main Office
site	Branch Office
holiday	2027-01-05
visit	1	MON	AM	1
visit	2	MON	AM	2
visit	1	MON	PM	1
```

`title`, `start`, `end` and `rotation` must appear exactly once. Each `staff` and `site` record adds a name in input order. `holiday` is optional and may repeat. Each record identifies a bank holiday or other organisation-wide closure date, not an individual staff absence. Each `visit` record specifies site index, weekday (`MON`–`SUN`), session (`AM`/`PM`) and positive staff position. Omitted visits mean zero; duplicate site/day/session records are rejected. Records after the header may appear in any order; staff and site order is their encounter order. Blank lines are permitted; no comment or quoting syntax is defined. Names and titles may contain spaces, commas and quotes, but not tabs, newlines or other ASCII control characters. Surrounding ASCII spaces are trimmed; duplicate names are checked by ASCII case folding (full Unicode case folding is outside this first implementation). No fixed name, site or staff count limits are imposed. Text output uses UTF-8 code point widths as a simple approximation; exact alignment of wide/combining Unicode characters is not guaranteed.

Save only valid configurations, including the original staff order. Parse into a temporary configuration, then validate before replacing the active one. Reject malformed records, unknown record types, missing fields and non-integer numeric values. Saving and loading the same valid configuration preserves its logical contents.

## 4. Processing functions

| Function | Responsibility |
|---|---|
| `trim`, `toLowerAscii`, `parseInteger` | Trim surrounding ASCII spaces, perform ASCII case folding and parse integers strictly. |
| `leap`, `monthDays`, `validDate`, `parseDate`, `formatDate`, `ordinal`, `nextDate`, `weekday` | Gregorian leap years, month lengths, strict ISO date validation and formatting, chronological iteration and weekday calculation. |
| `validate` | Validate date range, holidays, names, staff positions, nonempty pattern and simultaneous assignments. |
| `rotationWarning` | Use greatest common divisor of staff count and nonzero rotation step to identify incomplete cycles. Zero explicitly disables rotation. |
| `loadConfig`, `saveConfig` | Read/write the shared configuration format. |
| `generate` | Build report using the original weekly pattern and a rotation offset; do not mutate configuration. |
| `writeText`, `writeCsv` | Render report and CSV from the same generated rows. |
| `editSites`, `editVisit`, `editRotation` | Maintain ordered sites and their weekly allocations, individual visits and rotation step. |
| `checkDestination`, `outputFile`, `exportBoth` | Check destinations, write files and export text and CSV reports from the same generated report. |
| `interactive` | New configuration, edit parameters, load/save, display/export and quit. |

Calendar ordinal counts days from 0001-01-01 (Monday). Use integer Gregorian arithmetic; stop before incrementing the maximum supported date. The first date uses offset zero. On each subsequent Monday, add the rotation step modulo staff count, even on a holiday. For position `p`, resolve `staff[(offset + p - 1) % staff_count]`. Detect conflicts by checking positions per weekday/session before generation: a rotation is a bijection so a valid weekly matrix cannot introduce a conflict later. Include all weekdays, configured weekend days and designated holidays. On holidays, blank all assignments. The engine generates a planned schedule and does not model individual staff holidays, sickness or other absences. Active columns are ordered by site, AM before PM, and include only sessions used at least once in the weekly pattern.

## 5. Console and output

Menu: new, load, edit period, edit holidays, edit staff, edit sites, edit rotation, edit individual visit, display configuration, save, generate/review, export, quit. A new configuration prompts for all fields. Editing staff replaces the ordered staff list; staff positions retain their numeric meanings. The Edit sites submenu supports renaming a site without changing its visits, adding a site with no visits, deleting a site and its visits after confirmation (at least one site must remain), and moving an entire site to a new report position without losing its visits. Site names must remain unique. A successful load replaces the entire configuration, including staff, sites, holidays and visits; each review or export generates a fresh report. Loading an invalid file retains the current draft. Drafts may be temporarily invalid while being edited. Generation and saving require a valid configuration.

Text report: title, ISO date, abbreviated weekday, dynamically padded site/session columns, status and weekly separators. CSV header: `date,<site>_AM,<site>_PM,...,status`; status is `BANK HOLIDAY` or empty. Quote CSV fields containing commas, quotes or line breaks, doubling embedded quotes. Output files are UTF-8; no printer control sequences.

Individual staff holidays and other absences are managed outside ROTA by amending a separate copy of the exported text or CSV report. The administrator may substitute an available member of staff, reschedule a visit or clear the affected assignment if the visit is cancelled, and is responsible for checking availability, cover and conflicting assignments. Manual amendments are not validated by ROTA, do not modify the TSV configuration and are not reproduced on regeneration. Retain the amended report separately. The `BANK HOLIDAY` status and shared configuration format are unchanged.

Interactive saves and exports prompt before replacing existing files. Unattended mode refuses existing output files. Output destinations must not be directories or symbolic links; text and CSV destinations must refer to different files. From the repository root in Git Bash:

```bash
./cpp/rota.exe --generate configuration.tsv report.txt report.csv
```

Exit status 0 = success, 1 = input/configuration/output error, 2 = invalid command-line usage. Errors and rotation warnings go to stderr in unattended mode. Validate before opening report files. An I/O failure may leave an incomplete file; do not treat it as a successful export. No claim of atomic multi-file output is made.

## 6. Testing

Use the shared configuration fixtures in `test/cpp-test/` and original CSVs in `original-PRIMOS/output/`. The historical tests compare every date and assignment cell, disregarding the additional status column. Additional tests cover dates, rotation, holidays, weekend visits, conflicts, invalid configuration, long names, CSV quoting, save/load, output overwrite protection, site maintenance (rename, add, move, delete, duplicate names, cancelled deletion and protection of the last site), and complete replacement of an existing configuration on successful reload. The supplied Python 3 regression script is a development tool only; ROTA itself has no Python dependency.

Windows example from the repository root in Git Bash:

```bash
python test/cpp-test/test_rota.py cpp/rota.exe
```

The JavaScript implementation uses the same configuration syntax and logical report requirements. Exact visual text alignment need not match across platforms.

### Initial verification — 7 December 2026

Compiled on Linux with GCC 14.2.0 (`-std=c++17 -Wall -Wextra -Wpedantic -O2`), with no compiler diagnostics. All 18 Python regression test methods passed. Both historical reports match all 55 dates and all 330 assignment cells (176 populated and 154 blank) per case. An additional calendar test checks 5,844 consecutive dates and their weekday labels against Python's Gregorian calendar. These initial tests include console input through redirected stdin, not direct keyboard operation on Windows. This is the historical initial verification result, superseded by the expanded test suite below.

### Final C++ verification — 8 December 2026

The developer completed manual acceptance testing on Windows before the final source readability refactoring. This covered configuration loading and saving, period and holiday maintenance, staff maintenance, site renaming, adding, moving and deleting, rotation steps of one and two (including the incomplete-cycle warning), individual visits, configuration display, report generation and text/CSV export. New configuration entry is covered by the automated regression suite. The refactoring expanded the source and renamed utility functions without changing the shared configuration format or intended scheduling behaviour.

Following the refactoring, the developer ran the expanded regression suite on Windows and reported the following results:

| Check | Result |
|---|---|
| Regression test methods | 23/23 passed |
| Failures or errors | None reported |
| Execution time | 2.073 seconds |
| Summer 1987 historical comparison | Passed: 55 dated rows, 176 populated and 154 blank assignment cells |
| Spring 1988 historical comparison | Passed: 55 dated rows, 176 populated and 154 blank assignment cells |
| Calendar comparison against Python | Passed: 5,844 consecutive dates and weekday labels |
| Site maintenance and complete configuration replacement | Passed |
| Windows manual acceptance | Passed before final readability refactoring |

The C++ implementation is the reference baseline for the completed JavaScript application. The developer reported 16/16 JavaScript engine tests and 5/5 browser tests passing on Windows after the readability review, including cross-implementation comparisons and mobile-width browser checks. See the [Web Technical Specification](../web/TECHNICAL_SPECIFICATION.md) for those results and the later UK date-interface test whose execution result remains unconfirmed. The results above distinguish the developer's final Windows C++ regression run from the earlier manual acceptance and Linux verification.

Known implementation restrictions: ASCII-only case folding of names; approximate Unicode report widths; TSV fields exclude ASCII control characters; a very large date range/site matrix can exhaust memory because the report is held in memory. These are documented limits rather than completed tests of every possible input.
