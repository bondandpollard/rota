# ROTA — Web Technical Specification

**Version:** 0.1 — implementation for acceptance testing  
**Date:** 8 December 2026  
**Functional requirements:** [FUNCTIONAL_SPECIFICATION.md](../documents/FUNCTIONAL_SPECIFICATION.md)  
**Reference implementation:** [C++ Technical Specification](../cpp/TECHNICAL_SPECIFICATION.md)

## 1. Implementation

A static HTML, CSS and JavaScript application. No framework, database, server-side processing, registration, build step or external runtime dependency is required. Open `web/index.html` in a modern browser, or serve the four runtime files from a static website directory.

| File | Purpose |
|---|---|
| `index.html` | Configuration form, controls and report container. |
| `rota.css` | Responsive screen layout, horizontally scrollable report and print styling. |
| `rota-engine.js` | Calendar, TSV parsing/serialisation, validation, allocation and text/CSV generation. |
| `rota.js` | Browser events, editable draft, site maintenance, report rendering, local file import and downloads. |

The engine exposes `RotaEngine` to the browser and exports the same object to Node.js for regression tests. The browser uses ordinary deferred scripts rather than ES modules so a local copy can be opened without a web server, subject to browser policy.

## 2. Data model and scheduling

| Object | Fields |
|---|---|
| Date | `year`, `month`, `day` (integers). |
| Configuration | `title`, `start`, `end`, `holidays`, `staff`, `sites`, `rotation`. Dates are ISO strings. |
| Site | `name`, `visits` (seven independently allocated arrays of two staff positions). |
| Column | `site`, `session`, `label`. |
| Row | `date` (ISO string), `holiday`, `names`. |
| Report | `title`, `columns`, `rows`. |

Indices and semantics match C++: Monday = 0, AM = 0, staff positions are one-based, and zero means no visit. Calendar arithmetic uses integers, not the browser's local date or timezone facilities. The staff offset increases on every subsequent Monday, including holidays. Generation does not modify the supplied configuration. The shared rules determine active columns, dates, holiday suppression and warnings.

The engine uses the same validation and file formats as the C++ reference, including ASCII-space trimming, ASCII-only case folding, Gregorian dates (0001–9999), optional BOM and CRLF, and integer positions. `parseInteger` limits parsed values to signed 32-bit integers, matching the tested C++ compiler. The browser file reader rejects malformed UTF-8; valid UTF-8 is the shared format. Output uses LF line endings and no BOM. Text widths are measured in Unicode code points, as in C++; wide or combining characters can cause imperfect monospaced alignment.

## 3. Browser interface

- Enter title and dates in ISO format, staff names and holidays one per line, and the weekly rotation step. Empty lines in the multiline lists are ignored. The staff order determines the numeric positions; changing the list does not rewrite visit allocations. An invalid staff position remains visible for correction.
- Add a site with an empty seven-by-two visit matrix. Rename or move the entire site, retaining its visits. Deletion requires confirmation; the final site cannot be deleted. Temporarily invalid draft names and configurations are permitted but cannot be saved or generated.
- Use `Load TSV file` to import a local configuration. Parse and validate the candidate before replacing the active draft. If loading fails, retain the previous draft and report. A successful import or any subsequent edit invalidates the current report. Ignore an asynchronous import if a newer import or edit has superseded it.
- `New configuration` and `Load sample` replace the current draft after confirmation. The sample contains fictional staff and site names rather than historical staff data. The default rotation follows staff count until the operator explicitly edits it; imported rotations are preserved.
- `Generate rota` validates the draft, generates a report from the engine, renders a table with week boundaries and displays an advisory rotation warning if required. An invalid draft cannot generate a partial report.
- Save TSV or download text/CSV with user-selected leaf filenames. Blob URLs provide downloads without server-side data submission. The browser manages destination directories and overwrite/duplicate-file prompts. `Print report` invokes the browser print interface; print CSS hides the configuration and controls. Large numbers of columns may require a suitable print scale or paper size.

All user-supplied text is inserted using text content or input values rather than HTML injection. No configuration is persisted in cookies or local storage. Refreshing the page discards unsaved changes. Very large reports may exhaust memory or make the browser unresponsive, because both the generated data and HTML table are held in memory. CSV values remain unchanged for compatibility; import untrusted fields as text in spreadsheet software.

## 4. Testing

From the repository root, compile the C++ reference if needed:

```bash
g++ -std=c++17 -Wall -Wextra -pedantic cpp/rota.cpp -o cpp/rota.exe
python test/web-test/test_engine.py cpp/rota.exe
```

Node.js and Python 3 are development/test dependencies only. The test adapter `test/web-test/run_engine.js` executes the browser's actual engine. The Python suite reuses 15 existing engine-level test methods and adds a record-order/Unicode test. It compares text and CSV bytes against C++, checks independent historical and calendar expectations, verifies equivalent validation outcomes, and checks that JavaScript-saved configurations reload in both implementations. Existing C++ fixtures and original CSV references remain unchanged.

For optional automated browser acceptance testing:

```bash
python -m pip install playwright
python -m playwright install chromium
python test/web-test/test_browser.py
```

The test script starts a temporary loopback HTTP server for static assets. It covers historical imports and downloads, site maintenance and rotation, save/reload and failed import, new configuration and validation, mobile-width layout, and print invocation. The application itself does not require Python, Node.js, Playwright or a local server.

### Verification — 8 December 2026

- Engine: 16/16 test methods passed in 3.419 seconds using Node.js 22.16.0 and a freshly compiled GCC 14.2.0 Linux C++ reference. Both historical cases matched all 55 dates and 176 nonblank assignments per case; text and CSV were byte-identical to the C++ reference across the tested valid configurations.
- Both JavaScript files passed `node --check`.
- Browser tests were authored but could not execute beyond page navigation: the available managed Chromium blocked both local-file and loopback HTTP navigation (`ERR_BLOCKED_BY_ADMINISTRATOR`). Browser acceptance is outstanding; do not record a browser pass until the tests or manual checks are completed.

### Manual acceptance checklist

- [ ] Open `web/index.html` in a normal desktop browser; load the sample and generate.
- [ ] Load `test/cpp-test/summer_1987.tsv`; generate 55 dated rows and 176 assignments.
- [ ] Rename, move, add and delete a site; retain allocations for renamed/moved sites.
- [ ] Change rotation and verify the incomplete-cycle warning for step 2 with eight staff.
- [ ] Edit staff, dates, holidays and visits; check validation of invalid values and conflicting assignments.
- [ ] Save TSV, reload it, then attempt an invalid load; verify complete replacement on success and retention on failure.
- [ ] Download text and CSV, and check print preview.
- [ ] Repeat historical spring fixture, including leap day; test mobile layout on a phone and other target browsers.

## 5. Website integration

After acceptance, copy the four runtime files to the Bond & Pollard site's `applications/rota/` directory and link to `applications/rota/index.html` from the proposed Applications page. No test fixtures containing historical staff names are required by the deployed application. Confirm navigation, branding, print and downloads on the actual website; update README and shared specification status after acceptance. No website or repository publication has yet been performed by this package.
