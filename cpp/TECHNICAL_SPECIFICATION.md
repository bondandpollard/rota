# ROTA — C++ Technical Specification

**Version:** 0.1  
**Date:** 7 December 2026  
**Functional requirements:** [FUNCTIONAL_SPECIFICATION.md](../documents/FUNCTIONAL_SPECIFICATION.md)

## 1. Implementation

A standalone C++17 console application in `rota.cpp`, using only standard libraries. Compile with GCC/MinGW (or another C++17 compiler):

```bat
g++ -std=c++17 -Wall -Wextra -pedantic rota.cpp -o rota.exe
rota.exe
```

The original PRIMOS and Free Pascal implementations remain unchanged. Keep the calendar, validation, scheduling, serialisation, reporting and console functions separate within one source file. Split into compilation units only if warranted later.

## 2. Data model

| Type | Contents |
|---|---|
| `Date` | Year, month, day; Gregorian validation, ISO format and day ordinal. |
| `Site` | Name and a seven-day by two-session matrix of staff positions. Zero = no assignment. |
| `Config` | Title, start/end dates, holiday set, ordered staff and sites, weekly left rotation step. |
| `Column` | Site index and AM/PM session. |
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

`title`, `start`, `end` and `rotation` must appear exactly once. Each `staff` and `site` record adds a name in input order. `holiday` is optional and may repeat. Each `visit` record specifies site index, weekday (`MON`–`SUN`), session (`AM`/`PM`) and positive staff position. Omitted visits mean zero; duplicate site/day/session records are rejected. Records after the header may appear in any order; staff and site order is their encounter order. Blank lines are permitted; no comment or quoting syntax is defined. Names and titles may contain spaces, commas and quotes, but not tabs, newlines or other ASCII control characters. Surrounding ASCII spaces are trimmed; duplicate names are checked by ASCII case folding (full Unicode case folding is outside this first implementation). No fixed name, site or staff count limits are imposed. Text output uses UTF-8 code point widths as a simple approximation; exact alignment of wide/combining Unicode characters is not guaranteed.

Save only valid configurations, including the original staff order. Parse into a temporary configuration, then validate before replacing the active one. Reject malformed records, unknown record types, missing fields and non-integer numeric values. Saving and loading the same valid configuration preserves its logical contents.

## 4. Processing functions

| Function | Responsibility |
|---|---|
| `parseDate`, `ordinal`, `nextDate`, `weekday` | Strict ISO dates, Gregorian leap years, chronological iteration and weekday calculation. |
| `validate` | Validate date range, holidays, names, staff positions, nonempty pattern and simultaneous assignments. |
| `rotationWarning` | Use greatest common divisor of staff count and nonzero rotation step to identify incomplete cycles. Zero explicitly disables rotation. |
| `loadConfig`, `saveConfig` | Read/write the shared configuration format. |
| `generate` | Build report using the original weekly pattern and a rotation offset; do not mutate configuration. |
| `writeText`, `writeCsv` | Render report and CSV from the same generated rows. |
| `interactive` | New configuration, edit parameters, load/save, display/export and quit. |

Calendar ordinal counts days from 0001-01-01 (Monday). Use integer Gregorian arithmetic; stop before incrementing the maximum supported date. The first date uses offset zero. On each subsequent Monday, add the rotation step modulo staff count, even on a holiday. For position `p`, resolve `staff[(offset + p - 1) % staff_count]`. Detect conflicts by checking positions per weekday/session before generation: a rotation is a bijection so a valid weekly matrix cannot introduce a conflict later. Include all weekdays, configured weekend days and designated holidays. On holidays, blank all assignments. Active columns are ordered by site, AM before PM, and include only sessions used at least once in the weekly pattern.

## 5. Console and output

Menu: new, load, edit period, edit holidays, edit staff, edit sites, edit rotation, edit individual visit, display configuration, save, generate/review, export, quit. A new configuration prompts for all fields. Editing staff or sites replaces the corresponding ordered list; site patterns remain associated with existing exact site names, and staff positions retain their numeric meanings. Changing list order can change assignments: validate before generating. Drafts may be temporarily invalid while being edited. Loading an invalid file retains the current draft. Generation and saving require a valid configuration.

Text report: title, ISO date, abbreviated weekday, dynamically padded site/session columns, status and weekly separators. CSV header: `date,<site>_AM,<site>_PM,...,status`; status is `BANK HOLIDAY` or empty. Quote CSV fields containing commas, quotes or line breaks, doubling embedded quotes. Output files are UTF-8; no printer control sequences.

Interactive exports prompt before replacing existing files. Unattended mode refuses existing output files:

```bat
rota.exe --generate configuration.tsv report.txt report.csv
```

Exit status 0 = success, 1 = input/configuration/output error, 2 = invalid command-line usage. Errors and rotation warnings go to stderr in unattended mode. Validate before opening report files. An I/O failure may leave an incomplete file; do not treat it as a successful export. No claim of atomic multi-file output is made.

## 6. Testing

Use the shared configuration fixtures in `test/cpp-test/` and original CSVs in `original-PRIMOS/output/`. The historical tests compare every date and assignment cell, disregarding the additional status column. Additional tests cover dates, rotation, holidays, weekend visits, conflicts, invalid configuration, long names, CSV quoting, save/load and output overwrite protection. The supplied Python 3 regression script is a development tool only; ROTA itself has no Python dependency.

Windows example from the repository root:

```bat
python test\cpp-test\test_rota.py cpp\rota.exe
```

The JavaScript implementation will use the same configuration syntax and logical report requirements. Exact visual text alignment need not match across platforms.

### Initial verification — 7 December 2026

Compiled on Linux with GCC 14.2.0 (`-std=c++17 -Wall -Wextra -Wpedantic -O2`), with no compiler diagnostics. All 18 Python regression test methods passed. Both historical reports match all 55 dates and all 330 assignment cells (176 populated and 154 blank) per case. An additional calendar test checks 5,844 consecutive dates and their weekday labels against Python's Gregorian calendar. These tests include console input through redirected stdin, not direct keyboard operation on Windows. A Windows/MinGW compilation and interactive smoke test remain outstanding; the JavaScript cross-implementation tests are deferred until that version exists.

Known implementation restrictions: ASCII-only case folding of names; approximate Unicode report widths; TSV fields exclude ASCII control characters; a very large date range/site matrix can exhaust memory because the report is held in memory. These are documented limits rather than completed tests of every possible input.
