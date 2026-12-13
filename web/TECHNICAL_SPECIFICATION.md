# ROTA — Web Technical Specification

**Version:** 1.2 — Clarified holiday and absence management; UK date browser regression verification pending  
**Date:** 9 December 2026  
**Documentation reviewed:** 13 December 2026  
**Functional requirements:** [FUNCTIONAL_SPECIFICATION.md](../documents/FUNCTIONAL_SPECIFICATION.md)  
**Reference implementation:** [C++ Technical Specification](../cpp/TECHNICAL_SPECIFICATION.md)

## 1. Implementation

A static HTML, CSS and JavaScript application. No framework, database, server-side processing, registration, build step or external runtime dependency is required. **[Launch ROTA on the Bond & Pollard website](https://www.bondpollard.co.uk/applications/rota/index.html)** · [GitHub Pages version](https://bondandpollard.github.io/rota/web/). A local copy can also be opened using `web/index.html` in a modern browser, or served from a static website directory.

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

Indices and semantics match C++: Monday = 0, AM = 0, staff positions are one-based, and zero means no visit. Calendar arithmetic uses integers, not the browser's local date or timezone facilities. The staff offset is advanced by the configured rotation step, modulo the staff count, on every subsequent Monday, including holidays. The first date uses the initial staff order. Generation does not modify the supplied configuration. The shared rules determine active columns, dates, holiday suppression and warnings.

The `holidays` collection represents bank holidays and other organisation-wide closure dates, not individual staff absences. All visits on a designated date are suppressed and the existing `BANK HOLIDAY` report label is retained. The engine generates a planned rota from the recurring weekly pattern and rotation; individual staff holidays, sickness and other absences are managed outside the scheduling engine.

The engine uses the same validation and file formats as the C++ reference, including ASCII-space trimming, ASCII-only case folding, Gregorian dates (0001–9999), optional BOM and CRLF, and integer positions. `parseInteger` limits parsed values to signed 32-bit integers, matching the tested C++ compiler. The browser file reader rejects malformed UTF-8; valid UTF-8 is the shared format. Output uses LF line endings and no BOM. Text widths are measured in Unicode code points, as in C++; wide or combining characters can cause imperfect monospaced alignment.

### 2.1 Scheduling engine functions

`rota-engine.js` encapsulates its implementation in `RotaEngine`, exposing a frozen public interface. Internal helper functions are not exported.

| Functions | Responsibility |
|---|---|
| `trim`, `toLowerAscii`, `parseInteger` | Shared text and integer parsing rules. |
| `leap`, `monthDays`, `parseDate`, `formatDate`, `ordinal`, `weekday`, `nextDate` | Gregorian calendar arithmetic; ordinal zero represents Monday 0001-01-01. |
| `newSite` | Create seven independent AM/PM allocation pairs, initially zero. |
| `checkName`, `checkUniqueNames`, `validate` | Validate names, dates, rotation and positions; detect same-session conflicts across sites. |
| `gcd`, `rotationWarning` | Detect an incomplete rotation cycle using the greatest common divisor. |
| `loadConfig`, `saveConfig` | Parse and validate shared TSV records; resolve visits after reading sites; serialise the initial configuration. |
| `generate` | Select active report columns, advance dates and resolve numbered positions to staff names using the weekly staff offset. |
| `csvField`, `writeCsv` | Escape CSV fields and generate the dated assignment/status records. |
| `width`, `pad`, `writeText` | Calculate text column widths, pad fields and insert weekly separators. |

The configuration record format is defined in the [C++ Technical Specification](../cpp/TECHNICAL_SPECIFICATION.md). The engine accepts records in any order after the header, requires the title, start, end and rotation records exactly once, retains encounter order for staff and sites, and deduplicates holiday dates. Site numbers in visit records and staff positions are one-based; the internal site and session indices in report columns are zero-based.

## 3. Browser interface

- Enter the title, start/end dates in `DD-MM-YYYY` format, staff names and bank holidays or organisation-wide closure dates (also `DD-MM-YYYY`) one per line, and the weekly rotation step. Empty lines in the multiline lists are ignored. The staff order determines the numeric positions; changing the list does not rewrite visit allocations. An invalid staff position remains visible for correction.
- Add a site with an empty seven-by-two visit matrix. Rename or move the entire site, retaining its visits. Deletion requires confirmation; the final site cannot be deleted. Temporarily invalid draft names and configurations are permitted but cannot be saved or generated.
- Use `Load TSV file` to import a local configuration. Parse and validate the candidate before replacing the active draft. If loading fails, retain the previous draft and report. A successful import or any subsequent edit invalidates the current report. Ignore an asynchronous import if a newer import or edit has superseded it.
- `New configuration` and `Load sample` replace the current draft after confirmation. The sample contains fictional staff and site names rather than historical staff data. The default rotation follows staff count until the operator explicitly edits it; imported rotations are preserved.
- `Generate rota` validates the draft, generates a report from the engine, renders a table with week boundaries and displays an advisory rotation warning if required. An invalid draft cannot generate a partial report.
- Save TSV or download text/CSV with user-selected leaf filenames. Blob URLs provide downloads without server-side data submission. The browser manages destination directories and overwrite/duplicate-file prompts. `Print report` invokes the browser print interface; print CSS hides the configuration and controls. Large numbers of columns may require a suitable print scale or paper size.

To manage individual staff absences, the operator may amend a separate copy of the downloaded text or CSV report using a text editor or spreadsheet application, substituting available staff, rescheduling visits or clearing cancelled assignments. The operator is responsible for checking availability, conflicts and appropriate cover. External amendments are not validated by ROTA and do not update the browser report or saved TSV configuration. Regeneration will not reproduce these amendments; retain the amended report separately.

The browser draft stores dates in `DD-MM-YYYY` format. Imported ISO dates are converted for display; before saving or generating, the draft is converted to an ISO candidate and validated by the engine. The on-screen and printed report displays `DD-MM-YYYY`. The engine, TSV schema and text/CSV exports retain `YYYY-MM-DD`, preserving compatibility with C++. Invalid entered dates are reported in the input format.

All user-supplied text is inserted using text content or input values rather than HTML injection. No configuration is persisted in cookies or local storage. Refreshing the page discards unsaved changes. Very large reports may exhaust memory or make the browser unresponsive, because both the generated data and HTML table are held in memory. CSV values remain unchanged for compatibility; import untrusted fields as text in spreadsheet software.

### 3.1 Interface state and functions

| State | Responsibility |
|---|---|
| `config` | Editable configuration with UK-format dates; may be temporarily invalid. |
| `report` | Current generated report, or `null` after configuration changes. |
| `revision`, `importRequest` | Counters used to prevent an older asynchronous import from replacing more recent edits or imports. |
| `rotationEdited` | Preserve an explicitly chosen or imported rotation rather than applying the staff-count default. |

| Functions | Responsibility |
|---|---|
| `element`, `emptyConfig`, `sampleConfig` | DOM lookup and initial/fictional sample configuration creation. |
| `clearMessage`, `showMessage`, `attempt` | Clear and display errors or advisory warnings; handle synchronous action errors. |
| `invalidateReport`, `configurationChanged`, `replaceConfig` | Manage draft changes, report invalidation and replacement of the configuration. |
| `displayDate`, `inputDate` | Convert ISO dates for display and convert/validate UK input using the engine calendar. |
| `readNonblankLines`, `renderStaff` | Read staff/holiday lines and display the numbered staff reference. |
| `makeButton`, `makeCell`, `moveSite` | Construct interface controls and move sites without losing visits. |
| `makeVisitSelect`, `makeSiteControls`, `makeVisitTable`, `renderSites` | Construct site maintenance controls and weekly allocation tables. |
| `validatedConfig` | Read the current rotation field, convert draft dates to ISO and validate a candidate without altering the draft. |
| `renderReport`, `download` | Display the report and initiate browser-managed file downloads. |

Event handlers connect the HTML controls to these functions. The file import handler decodes UTF-8, validates the replacement through the engine and checks both counters before replacing the draft. The generate handler invalidates the previous report before validation, renders a successful result, then displays any rotation warning. The HTML element identifiers and CSS classes form the interface contract between the four runtime files. CSS provides responsive layout and a landscape print stylesheet that hides configuration and export controls.

## 4. Testing

From the repository root, compile the C++ reference if needed:

```bash
g++ -std=c++17 -Wall -Wextra -pedantic cpp/rota.cpp -o cpp/rota.exe
python test/web-test/test_engine.py
```

The engine suite defaults to `cpp/rota.exe`. An alternative compiled reference can be supplied as its first argument.

Node.js and Python 3 are development/test dependencies only. The test adapter `test/web-test/run_engine.js` executes the browser's actual engine. The Python suite reuses 15 existing engine-level test methods and adds a record-order/Unicode test. It compares text and CSV bytes against C++, checks independent historical and calendar expectations, verifies equivalent validation outcomes, and checks that JavaScript-saved configurations reload in both implementations. Existing C++ fixtures and original CSV references remain unchanged.

To install the browser test dependencies (once per test environment) and run the automated browser suite:

```bash
python -m pip install playwright
python -m playwright install chromium
python test/web-test/test_browser.py
```

The test script starts a temporary loopback HTTP server for static assets. It covers historical imports and downloads, site maintenance and rotation, save/reload and failed import, new configuration and validation, mobile-width layout, and print invocation. The application itself does not require Python, Node.js, Playwright or a local server.

### Verification — 8 December 2026

The developer confirmed the following Windows results. The initial timed runs preceded the final web source readability review; the final regression runs were performed after replacing both JavaScript files, HTML and CSS.

| Suite | Initial Windows result | Final post-refactoring result |
|---|---|---|
| JavaScript engine | 16/16 passed in 10.322 seconds; Node.js v26.14.0 | 16/16 passed |
| Browser interface | 5/5 passed in 5.890 seconds; Playwright/Chromium | 5/5 passed |
| Web total | 21/21 passed | 21/21 passed |

Final execution times were not recorded in the developer's confirmation. The C++ reference separately passed all 23 regression tests after its readability refactoring (2.073 seconds), giving 44 successful automated tests across the two modern implementations.

The engine suite checks both historical cases (55 dates and 176 assignments per case), independent calendar expectations, validation, configuration round trips and byte-for-byte text/CSV comparisons against C++ for the tested valid configurations. The original browser suite contains five tests: `test_mobile_and_print`, `test_new_configuration_and_validation`, `test_save_reload_and_failed_import`, `test_site_maintenance_and_rotation` and `test_summer_and_spring`.

The date-presentation enhancement adds `test_uk_date_interface_and_iso_exports` and updates the existing date-entry test. The earlier results are retained as the baseline; rerun the six browser tests to verify this change. No execution result for the expanded suite has been recorded.

The original managed Chromium navigation restriction prevented browser testing in the earlier environment; it did not prevent the subsequent successful Windows runs. No outstanding functional defects were identified by the completed tests.

### Acceptance checklist

Manual acceptance preceded the final readability review; the complete manual sequence was not repeated after refactoring. Automated coverage supplements the manual checks.

- [x] Load the fictional sample and generate a report in a desktop browser.
- [x] Load the summer 1987 configuration; generate 55 dated rows and 176 assignments.
- [x] Rename, move, add and delete sites; retain allocations for renamed/moved sites.
- [x] Change rotation; check the incomplete-cycle warning (also covered by automated testing).
- [x] Edit staff, dates, holidays and visits; check invalid periods and conflicting assignments.
- [x] Save and reload a configuration; check failed import retention and successful replacement (automated browser coverage).
- [x] Download text and CSV and check print preview.
- [x] Test the spring 1988 fixture, including leap day, and mobile-width layout (automated browser coverage).
- [x] Complete readability review of all four runtime files and rerun both web suites (pre-date-enhancement baseline).
- [ ] Record the expanded six-test browser regression result for UK date presentation and ISO exports.

The completed tests establish acceptance for the tested Windows browser environment and mobile-width viewport. A separate physical-device or cross-browser compatibility matrix has not been recorded. Deployment-specific verification remains outstanding.

## 5. Website integration

Local acceptance of the recorded baseline is complete. The accepted browser implementation is committed in the public GitHub repository, with GitHub Pages enabled. The Bond & Pollard website integration was reported complete by the developer; separate deployed-site acceptance results have not been recorded.

**[Launch ROTA on the Bond & Pollard website](https://www.bondpollard.co.uk/applications/rota/index.html)** · [GitHub Pages version](https://bondandpollard.github.io/rota/web/)

The Bond & Pollard website uses `applications/rota/` as the application directory and links to it from the [Applications page](https://www.bondpollard.co.uk/applications.php) and [technical article](https://www.bondpollard.co.uk/blog14.php). For subsequent deployments, copy the four runtime files together from the tested `web/` directory. Verify navigation, branding, generation, configuration import/export, report downloads, mobile presentation and printing in each deployed environment. Record the results separately from local regression testing.

No historical staff fixtures are required by the deployed application. The author confirms ownership of the original Pascal software; review privacy of historical staff records separately from software licensing.
