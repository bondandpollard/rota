# ROTA — Staff Rota Generator

**Original developer:** Ian Bond  
**Developed:** June 1987, Computer Services Department, Manchester Polytechnic (now Manchester Metropolitan University)  
**Original environment:** PRIME 850 (SYSA), PRIMOS, Pascal and Command Procedure Language (CPL)  
**Recovered:** December 2026

## Licence

Copyright (c) 1987 Ian Bond — original Pascal software and documentation.
Copyright (c) 2026 Bond & Pollard Ltd — restored and modernised implementations.

Released under the MIT Licence. See [LICENSE](LICENSE) for details. The original software is owned by Ian Bond, as confirmed by the author; the licence does not grant rights over third-party material or personal information in historical records.

## 1. Introduction

I wrote this application in 1987, aged 18, whilst undertaking a Manpower Services Commission-funded NCC Data Processing Threshold Diploma course at Manchester Polytechnic. I provided the software to the Polytechnic for its use and retained ownership of the original Pascal software. The purpose was to produce the Advisory Rota for the Polytechnic's programming staff, allocating staff to advisory sessions across several sites during an academic term.

I taught myself Pascal and PRIMOS using the system help facility. My development environment consisted of an 80-column by 25-line VDU and a printer. I debugged the program by printing source listings and annotating them with a pencil.

The application generates a staff rota from interactive input, calculates dates and days of the week, rotates staff assignments each week and writes a formatted report to a text file. CPL scripts automate compilation, linking, execution and printing.

The original electronic files were reconstructed in December 2026 from photographs of the surviving printouts, with the assistance of AI. Two historical reports, from summer 1987 and spring 1988, have also been recovered. The original systems documentation is dated 1 June 1987; the Pascal listing records a last modification date of 3 June 1987 and a print date of 5 June 1987.

This README documents the historical ROTA V3 application, its restoration and modernisation. The historical functional specification, technical specification and user guide are based on the recovered source and the original [systems documentation](original-PRIMOS/documentation/SYSDOC.txt) and [user documentation](original-PRIMOS/documentation/USERDOC.DATA). It is not an original 1987 document. Where the implementation differs from the stated requirements, the differences are identified rather than silently corrected.

**Restoration status (7 December 2026):** The original Pascal source, CPL scripts, documentation and two historical reports have been recovered. The [Free Pascal implementation](pascal/rota.pas) compiles and runs on Windows, nearly forty years after the original application was developed. Both Pascal versions are now preserved unchanged. The summer 1987 trial reproduces all 55 dated rows and 176 historical staff assignments, with an additional AYT PM column caused by the entered configuration; full historical acceptance and boundary testing remain outstanding.

**Modernisation status (8 December 2026):** The standalone C++17 application is implemented. It reproduces both historical rotas, supports editable and reusable configurations, and generates text and CSV reports. Manual acceptance testing is complete for the existing-configuration workflow, with new configuration creation covered by automated tests. Following source code readability improvements, all 23 regression tests passed on Windows in 2.073 seconds.

The JavaScript web application is also implemented and tested. It runs directly in a browser, shares the C++ configuration format and reproduces the same historical rotas. Manual browser acceptance testing and all 21 automated web tests passed on Windows, including the final regression run following the source readability review. These results precede the later UK date-presentation enhancement, for which the expanded browser suite has not yet been confirmed. The accepted browser implementation is committed in the public GitHub repository, with GitHub Pages enabled. The Bond & Pollard website integration was reported complete by the developer; separate deployed-site acceptance results have not been recorded.

**[Launch ROTA on the Bond & Pollard website](https://www.bondpollard.co.uk/applications/rota/index.html)** · [GitHub Pages version](https://bondandpollard.github.io/rota/web/)

Website resources: [Technical article — From Pascal to JavaScript: Modernising a 1987 Application](https://www.bondpollard.co.uk/blog14.php), [Applications](https://www.bondpollard.co.uk/applications.php) and [Downloads](https://www.bondpollard.co.uk/downloads.php).

The modern implementations share the [Functional Specification](documents/FUNCTIONAL_SPECIFICATION.md). Implementation details are documented in the [C++ Technical Specification](cpp/TECHNICAL_SPECIFICATION.md) and [Web Technical Specification](web/TECHNICAL_SPECIFICATION.md).

| Implementation | Status |
|---|---|
| Original PRIMOS Pascal and CPL | Recovered; historical archive |
| Free Pascal | Compiles and runs; preserved working restoration |
| C++ | Implemented; manual acceptance and 23 automated regression tests passed |
| JavaScript web application | Implemented and published; local manual acceptance and 21 automated baseline tests passed; expanded date-interface suite and deployed-site checks unconfirmed |

The Polytechnic's rota had previously been prepared manually in a text file. The application automated that recurring administrative task using the facilities available in 1987.

## 2. Functional specification — original ROTA V3

### 2.1 Purpose

The application produces an advisory staff rota for one academic term. It must:

1. Obtain the start and end dates of the term, together with any bank holidays.
2. Obtain the names of the sites and members of staff.
3. Record the morning and afternoon visiting requirements for each site and weekday.
4. Allocate staff in accordance with the established weekly advisory rota pattern.
5. Rotate staff between successive weeks to distribute duties.
6. Omit normal weekend assignments and suppress visits on specified bank holidays.
7. Produce a titled report containing dated assignments and weekly headings.
8. Allow the operator to regenerate the rota or exit, review the output and optionally print it.

The original application is a specialised deterministic rota generator, not a general-purpose scheduling or optimisation engine. It does not accept individual staff availability, preferences, sickness, annual leave, travel constraints or arbitrary assignment rules.

### 2.2 Input data

All data is entered interactively; there is no separate persistent configuration file in the recovered Pascal source.

| Input | Original accepted range or representation |
|---|---|
| Start date | Day, month and two-digit year entered separately; year 84–99 |
| End date | Same representation; intended to be later than start date |
| Number of bank holidays | 0–8 |
| Bank holiday dates | Day, month and year for each holiday |
| Number of sites | 1–10 accepted by input routine; allocation implemented for five sites |
| Site name | 1–3 characters; the guide requests three-letter abbreviations |
| Number of staff | 1–20 accepted by input routine; standard five-site pattern requires at least five |
| Staff name | 1–8 characters accepted; stored in a `STRING[10]` |
| Weekly visits | Y/N for each site and Monday–Friday, followed by separate AM and PM responses if visiting |
| Report title | 1–30 characters |
| Regenerate | Y or y repeats data entry; N exits |

The original code performs range and length checks but does not fully validate calendar dates or nonnumeric input. See section 6. The order of the sites and staff is significant.

### 2.3 Standard visiting requirements

The five-site pattern documented in 1987 and used in both recovered reports is:

| Site (input order) | Monday | Tuesday | Wednesday | Thursday | Friday |
|---|---|---|---|---|---|
| 1 — JDX | AM + PM | AM + PM | AM + PM | AM + PM | AM + PM |
| 2 — AYT | — | AM | — | AM | — |
| 3 — HOL | — | PM | — | PM | — |
| 4 — DID | — | — | PM | — | — |
| 5 — GAS | — | — | PM | — | — |

This requires 16 half-day assignments per full week, filled using five staff positions. The same member of staff covers both sessions at JDX on a given day.

### 2.4 Staff allocation and rotation

The original `get_rota` algorithm allocates staff positions as follows for the standard pattern:

| Site | Monday | Tuesday | Wednesday | Thursday | Friday |
|---|---:|---:|---:|---:|---:|
| JDX | 1 | 2 | 3 | 4 | 5 |
| AYT | — | 1 | — | 1 | — |
| HOL | — | 3 | — | 3 | — |
| DID | — | — | 2 | — | — |
| GAS | — | — | 4 | — | — |

The numbers identify positions in the staff array rather than individual names. The same allocation matrix is reused each week; the ordering of the staff array changes.

For example, with eight staff labelled A–H, the first three weeks would use these orders:

```text
Week 1: A B C D E | F G H
Week 2: F G H A B | C D E
Week 3: C D E F G | H A B
```

The first five positions are used in each full week. When there are more than five staff, the list is rotated left by five positions at the next Monday. When there are exactly five, the last name moves to the front instead. This is a fixed rotation policy, not a guarantee of equal workload for every possible term length or visit pattern.

### 2.5 Dates and bank holidays

The intended date range is inclusive of the start and end dates. The program calculates weekdays and month transitions, including 29 February in leap years, within its original year range of 1984–1999.

Ordinary Saturdays and Sundays are not printed. A date explicitly supplied as a bank holiday is printed as `BANK HOLIDAY` instead of staff assignments (the recovered code can print a holiday even on a weekend). Weekly rotation still takes place on Monday, except on the initial date of the term.

The operator must supply holiday dates; the application does not calculate them automatically.

### 2.6 Output — `ADVISORY.DATA`

The application writes a plain-text report containing:

- A user-specified title.
- Column headings for each site's AM and/or PM sessions.
- The day of the month, weekday initial and month initial at weekly or monthly boundaries.
- Assigned staff names, padded to fixed-width fields, or blank spaces for sites not visited.
- Weekly headings on Mondays (and normally at the beginning of a term) and separators after Fridays.
- Bank holiday labels where applicable.
- Printer condensed-mode instructions in the original implementation, as documented in 1987.

Example from the recovered spring 1988 reference output (spacing normalised):

```text
SPRING TERM 1988

       JDX (am) JDX (pm) AYT (am) HOL (pm) DID (pm) GAS (pm)
11 M J F        F
12 T   G        G        F        H
13 W   H        H                          G        A
14 T   A        A        F        H
15 F   B        B

       ------------------------------------------------------
```

The file is overwritten whenever a new rota is generated. The original run script also deletes any existing file before starting. The operator should retain a separate copy of any report that must be preserved.

## 3. Technical specification — original ROTA V3

### 3.1 Application architecture

The original application uses a procedural architecture with an interactive Pascal program and two PRIMOS command procedures.

```text
Build:
  ROTA_V3.PAS --> PASCALS --> ROTA_V3.BIN --> BIND / VPASLB --> ROTA_V3.RUN

Operation:
  RUN_ROTA.CPL --> ROTA_V3.RUN <--- Operator at VDU
                         |
                         v
                   ADVISORY.DATA
                    /          \
             LF (screen)    SPOOL (printer)
```

The Pascal program owns data entry, scheduling, calendar processing and report generation. CPL handles file housekeeping, invocation of the application, screen display of the report and printer spooling. The original documentation calls the run script `ADV.CPL` and the build script `ROTA_V3.CPL`; the recovered copies are named `RUN_ROTA.CPL` and `COMPILE_ROTA.CPL` respectively.

### 3.2 Files

| File | Purpose |
|---|---|
| [`original-PRIMOS/ROTA_V3.PAS`](original-PRIMOS/ROTA_V3.PAS) | Original Pascal source transcription (460 lines) |
| [`original-PRIMOS/CPL/COMPILE_ROTA.CPL`](original-PRIMOS/CPL/COMPILE_ROTA.CPL) | Compilation and binding script |
| [`original-PRIMOS/CPL/RUN_ROTA.CPL`](original-PRIMOS/CPL/RUN_ROTA.CPL) | Execution, review and spool script |
| `ROTA_V3.BIN` | Original compiled object code (not recovered) |
| `ROTA_V3.RUN` | Original bound executable (not recovered) |
| `ADVISORY.DATA` | Generated text report; historical examples retained under `original-PRIMOS/output/` and working text fixtures under `test/` |
| [SYSDOC.DATA](original-PRIMOS/documentation/SYSDOC.DATA), [SYSDOC.txt](original-PRIMOS/documentation/SYSDOC.txt) | Recovered systems documentation, in historical and plain-text filenames |
| [USERDOC.DATA](original-PRIMOS/documentation/USERDOC.DATA), [USERDOC.txt](original-PRIMOS/documentation/USERDOC.txt) | Recovered user documentation, in historical and plain-text filenames |

The original photographs and PDF listings are retained under `original-PRIMOS/archive/`. The source transcription is an archival baseline, not a modern Pascal version. The working implementations and test material are separate from this archive.

| Modern file or directory | Purpose |
|---|---|
| [`pascal/rota.pas`](pascal/rota.pas) | Free Pascal implementation, adapted from the recovered source |
| `ADVISORY.DATA` | Generated in the working directory; not tracked in Git |
| [`cpp/rota.cpp`](cpp/rota.cpp) | Standalone C++17 rota generator |
| [`cpp/TECHNICAL_SPECIFICATION.md`](cpp/TECHNICAL_SPECIFICATION.md) | C++ implementation details |
| [`documents/FUNCTIONAL_SPECIFICATION.md`](documents/FUNCTIONAL_SPECIFICATION.md) | Shared modern functional requirements |
| [`test/cpp-test/`](test/cpp-test/) | C++ regression script and historical TSV configurations |
| [`web/index.html`](web/index.html) | Browser application and configuration interface |
| [`web/rota.css`](web/rota.css) | Responsive screen and print styles |
| [`web/rota-engine.js`](web/rota-engine.js) | Browser-independent calendar, validation, scheduling and file-format logic |
| [`web/rota.js`](web/rota.js) | Browser interface, file handling and report rendering |
| [`web/TECHNICAL_SPECIFICATION.md`](web/TECHNICAL_SPECIFICATION.md) | Web implementation details |
| [`test/web-test/`](test/web-test/) | JavaScript engine and automated browser regression tests |
| [`test/summer_1987/`](test/summer_1987/) | Working summer 1987 input and expected report |
| [`test/spring_1988/`](test/spring_1988/) | Working spring 1988 input and expected report |
| [`.gitignore`](.gitignore) | Git ignore rules for local/generated files |

### 3.3 Constants, types and global variables

The following declarations describe the original PRIMOS version. The Free Pascal compatibility changes are documented in section 6.2.

The global constant `n = 5` defines the number of staff positions required by the weekly rota. A separate local variable also named `n` in `get_rota` is initialised to zero; it is not the global constant.

| Identifier | Type / dimensions | Purpose |
|---|---|---|
| `STAFF`, `SITES` | `STRING[10]`, `STRING[3]` | Staff and site name types |
| `staff_name` | `ARRAY[1..20] OF STAFF` | Staff in current rotation order |
| `site_name` | `ARRAY[1..10] OF SITES` | Site identifiers in allocation order |
| `st_date`, `end_date`, `cur_date` | `ARRAY[0..2] OF INTEGER` | Day, month, year at indices 0, 1, 2 |
| `visit` | `ARRAY[1..10,0..6] OF INTEGER` | Weekly visiting requirements |
| `rota` | `ARRAY[1..10,0..6] OF INTEGER` | Weekly staff position assignments |
| `hd` | `ARRAY[1..10] OF INTEGER` | Weekly report heading requirements |
| `months` | `PACKED ARRAY[1..12] OF CHAR` | Month initials `JFMAMJJASOND` |
| `days` | `PACKED ARRAY[0..6] OF CHAR` | Weekday initials `SMTWTFS`, Sunday = 0 |
| `days_in_month` | `ARRAY[0..12] OF INTEGER` | Month lengths, with zero at index 0 |
| `bank_hol` | `ARRAY[1..8,0..2] OF INTEGER` | Up to eight holiday dates |
| `num_sites`, `num_staff`, `num_bh` | INTEGER | Active counts |
| `day` | INTEGER | Calculated weekday, Sunday 0 to Saturday 6 |
| `ly`, `start`, `end_of_term`, `error` | BOOLEAN | Leap year, initial date, completion and error flags |
| `f_ident` | TEXT | Output file handle |
| `ask` | CHAR | Main-loop response |

The Prime Pascal `VALUE` section initialises the month lengths and character arrays. `visit` encodes two half-day requirements as an integer: 0 = no visit, 1 = AM, 2 = PM, 3 = both. `hd` uses the same encoding, aggregated across the week. `rota` stores a one-based staff position or zero for no assignment; it does not separately store AM and PM assignments.

### 3.4 Program structure

The following line numbers refer to the recovered source, not independently numbered lines on the original paper listing.

| Line | Procedure | Responsibility |
|---:|---|---|
| 30 | `get_rota` | Populate the fixed site/day allocation matrix |
| 58 | `get_hd` | Determine which half-day headings each site needs |
| 86 | `when_visit` | Read visiting requirements; call allocation and heading routines |
| 115 | `get_staff` | Enter staff names and check lengths |
| 130 | `get_sites` | Enter site abbreviations and check lengths |
| 145 | `get_bh` | Enter holiday count and dates |
| 169 | `get_end` | Read term end date |
| 180 | `get_start` | Read term start date |
| 191 | `get_data` | Coordinate input and range checks |
| 224 | `inc_rota` | Rotate staff array at weekly boundary |
| 247 | `pr_name` | Print staff name and pad field; flag out-of-range position |
| 265 | `chk_rota` | Render staff allocations and blank fields for the current day |
| 293 | `head` | Print weekly column headings |
| 311 | `line` | Print weekly separator |
| 331 | `print` | Print a normal weekday row |
| 347 | `calc` | Calculate weekday, rotate staff, check holiday, print and advance date |
| 414 | `check` | Detect end date |
| 423 | `out_rota` | Open report, write title, control processing loop and close file |

The main program clears the screen, displays a welcome message, calls `get_data` and `out_rota`, and repeats if the operator answers Y or y to the regeneration question.

### 3.5 Processing logic

**Allocation.** `get_rota` iterates through the active sites and weekdays. For a visited day, site 1 receives the weekday number (1–5); sites 2–5 receive the position stored for site 1 on Monday, Wednesday, Tuesday and Thursday respectively. An unvisited day receives zero. This dependency on the first site's assignments is important: changing site 1's visiting pattern can remove or invalidate assignments elsewhere. No mapping is implemented for sites 6–10 in the recovered source.

**Rotation.** `inc_rota` copies the current staff list to a temporary array, then rearranges it. When `num_staff > n`, the names after position `n` move to the beginning, followed by the first `n` names. Otherwise the final name moves to position 1. The allocation indices remain unchanged, which separates weekly staff rotation from the site mapping.

**Calendar.** `calc` uses 1984 as a reference leap year. For year `yy`, it sets `a = yy - 84`, determines leap year using divisibility by four, and calculates an offset using completed years and leap days. It sums the month lengths before the current month, adds one for dates after February in a leap year, and calculates the weekday modulo seven. After output, it advances the day and handles February, month and year rollover.

**Report loop.** `out_rota` copies the start date to `cur_date`, sets the initial flags, calls `calc`, then calls `check` on the incremented date. After the loop reaches the end date, `calc` is called once more to process the final date. If a staff position exceeds the active staff count, `pr_name` sets the error flag and the loop stops, potentially leaving a partial report.

**Formatting.** `get_hd` determines whether each site requires one or two weekly columns. `chk_rota` uses this weekly value to print one or two copies of a staff name, or the corresponding blank field. It does not independently inspect the daily AM/PM flags when rendering a nonzero allocation; mixed AM-only/PM-only patterns for the same site are therefore a limitation. Staff names are padded to nine characters. The systems documentation describes condensed-mode escape sequences at the beginning and end of the report; the recovered Pascal source currently contains blank strings at those locations. The original control bytes have not been reconstructed with certainty.

## 4. User guide

### 4.1 Original PRIMOS environment (1987)

These instructions document the historical workflow. They are not Windows or Free Pascal commands and have not been executed on a restored PRIMOS system.

The original systems documentation identifies the machine as PRIME 850 (SYSA) and the path as `<CSDA>ZZ>ZZSTUD>`.

The recovered CPL scripts are stored in `original-PRIMOS/CPL/`. On PRIMOS, place copies of the scripts and Pascal source in the same working directory before issuing the following historical commands.

To compile using the recovered script name:

```text
CPL COMPILE_ROTA.CPL
```

The script contains the original commands:

```text
PASCALS ROTA_V3.PAS
BIND -LO ROTA_V3.BIN -LI VPASLB -LI
```

To run using the recovered script name:

```text
CPL RUN_ROTA.CPL
```

The original user guide instead specifies `CPL ADV.CPL` to run and `CPL ROTA_V3.CPL` to recompile. Use the actual filenames installed on the historical system.

### 4.2 Generating a rota

1. Enter the start date, day then month then two-digit year, pressing Enter after each.
2. Enter the end date in the same way.
3. Enter the number of bank holidays. Enter 0 if none are to be excluded; otherwise supply each holiday date.
4. Enter the number of sites. For the standard configuration, enter 5 and the names JDX, AYT, HOL, DID, GAS in that order.
5. Enter the number of staff, followed by each name in the desired initial rotation order. Use at least five staff for this standard pattern.
6. For each site, answer the visit question for Monday to Friday. If Y, answer the separate AM and PM questions. Use the table in section 2.3 for the historical example.
7. Enter a report title, e.g. `SPRING TERM 1988`.
8. The program opens `ADVISORY.DATA`, writes the report and closes the file.
9. Answer N to retain the rota and exit the Pascal program. Answer Y only if you intend to replace it.
10. The CPL script displays the file using `LF ADVISORY.DATA`. Review the output before printing.
11. If asked whether to spool the file, answer Y to print and supply the number of copies; otherwise answer N.

The original run script uses `SPOOL ADVISORY.DATA -AT ULC -COP %N% -LIST` to submit copies and list the spool queue.

### 4.3 Letter-quality printing

The original user documentation describes an alternative to the ULC condensed-mode printer:

1. Generate and review the rota, but decline the normal spool option.
2. Edit `ADVISORY.DATA` using `ED` with the appropriate terminal options.
3. Remove the condensed-mode instructions identified in the guide as `[4 w` and `[0 w`.
4. Insert a `1` at the start of the file and beside every seventh week's heading, as described in the original guide.
5. File the edited report and issue `SPOOL <filename>.<ext> -FTN -AT LETTER -LIST` using the chosen filename.

These are historical printer-specific instructions; the precise original escape bytes and carriage-control spacing remain unverified. Preserve the unedited output if it is needed for comparison.

### 4.4 Adding a site (original maintenance instructions)

The 1987 user guide explicitly states that additional sites require source changes. Its worked example adds a sixth site, visited on Monday morning by the sixth staff position. Change the global constant to `n=6` and extend the visited-day conditional in `get_rota`:

```pascal
ELSE IF a=6 THEN
    rota[a][b]:=6;
```

Remove the semicolon from the preceding branch, as instructed in the original guide, and recompile. Enter at least six staff and configure the sixth site for Monday AM only. This is a documented historical extension example, not a tested change to the archive. A modern general-purpose implementation should avoid requiring source edits for new allocation rules.

### 4.5 Running the restored Free Pascal version (Windows)

The original PRIMOS source is archived unchanged. The working version is [`pascal/rota.pas`](pascal/rota.pas). No PRIMOS emulator, CPL utility or RUNOFF installation is required.

**Prerequisite:** Install [Free Pascal](https://www.freepascal.org/) with its text-mode IDE.

1. Start the Free Pascal IDE with the repository's `pascal` directory as the working directory. For example, from the repository root in Windows Command Prompt, use `cd pascal`, then `fp` if the IDE is on PATH. Alternatively, open the IDE normally and set its working directory to `pascal`.
2. Open `rota.pas` using **File > Open**.
3. Select **Compile > Compile** (Alt+F9) to compile the program.
4. Select **Run > Run** (Ctrl+F9) to execute it.
5. Enter the dates, holidays, site names, staff names and visiting requirements described in section 4.2. Use the supplied [summer 1987 input](test/summer_1987/summer_1987_input.txt) or [spring 1988 input](test/spring_1988/spring_1988_input.txt) as a prompt-by-prompt guide. In the standard pattern, AYT is AM only on Tuesday and Thursday; HOL is PM only on those days.
6. Enter the report title. The program writes `ADVISORY.DATA` and reports that the file has been closed.
7. Answer N when asked whether to generate another rota. A subsequent run overwrites the previous report.
8. Open `ADVISORY.DATA` in a plain-text editor using a monospaced font. It is created in the program's working directory by the available Free Pascal source. If it is not in `pascal/`, check the IDE's working directory. A local `pascal/output/` directory may be used to retain copies of generated reports.

The original PRIMOS commands `LF` and `SPOOL` are not needed on Windows. View or print the report with a normal text editor. The input files contain reconstructed responses, not original machine-readable configuration files; the Pascal program has no built-in load/save facility.

**Alternative command-line build:** If the Free Pascal compiler is on PATH, use the following from the repository root in Windows Command Prompt:

```bat
cd pascal
fpc rota.pas
rota.exe
```

Compilation and interactive execution have been confirmed by the developer in the Free Pascal IDE. The alternative command-line build and automated input redirection have not been verified. The precise compiler version and language mode have not been recorded.

### 4.6 Viewing the historical results

The recovered reports can be read without installing a compiler. See the text and CSV fixtures in section 5. These are the historical reference data, not the current application output.

### 4.7 Running the C++ application

The C++ implementation requires a C++17 compiler to build from source. It uses only the standard library; Python 3 is required for the regression tests, not for running ROTA.

From the repository root, using GCC in Git Bash on Windows:

```bash
g++ -std=c++17 -Wall -Wextra -pedantic cpp/rota.cpp -o cpp/rota.exe
./cpp/rota.exe
```

The interactive menu provides:

| Option | Operation |
|---|---|
| 1 | New configuration |
| 2 | Load configuration |
| 3 | Edit period |
| 4 | Edit holidays |
| 5 | Edit staff |
| 6 | Edit sites (rename, add, delete or move) |
| 7 | Edit rotation |
| 8 | Edit visit |
| 9 | Display configuration |
| 10 | Save configuration |
| 11 | Generate and review |
| 12 | Export text and CSV |
| Q | Quit |

To reproduce the summer 1987 rota, select option 2 and enter `test/cpp-test/summer_1987.tsv`. Select option 11 to review it, or option 12 to export it to text and CSV files. The [spring 1988 configuration](test/cpp-test/spring_1988.tsv) can be loaded in the same way.

To create a new rota, select option 1 and enter the title, inclusive start/end dates (`YYYY-MM-DD`), bank holidays and other organisation-wide closure dates, ordered staff and sites, weekly rotation and AM/PM staff positions. Use zero for no visit. Staff positions are numbered from one; the rotation is the number of positions by which the staff list is rotated left each Monday after the initial date. A rotation of zero leaves the order unchanged.

Use options 3–8 to amend a configuration, option 9 to review its contents and option 10 to save it as a TSV file. Adding a site creates an empty weekly allocation matrix; renaming or moving a site preserves its existing visits. Deleting a site removes its visits after confirmation. A successful load replaces the current configuration; an invalid load leaves it unchanged. Saving and generating require a valid configuration.

The configuration format is UTF-8 tab-separated text, beginning with `ROTA` followed by a tab and `1` (the configuration format version). See the [C++ Technical Specification](cpp/TECHNICAL_SPECIFICATION.md) for the record format. Text reports can be viewed in a monospaced editor; CSV reports can be opened in a spreadsheet application. Existing output files require confirmation before interactive overwrite.

Reports can also be generated without interactive input:

```bash
./cpp/rota.exe --generate test/cpp-test/summer_1987.tsv summer_1987_report.txt summer_1987_report.csv
```

Use new output filenames: unattended generation refuses to overwrite existing files. Exit status 0 indicates success, 1 a processing error and 2 invalid command-line usage.

### 4.8 Running the JavaScript web application

Use the [website application](https://www.bondpollard.co.uk/applications/rota/index.html) or [GitHub Pages version](https://bondandpollard.github.io/rota/web/), or open [`web/index.html`](web/index.html) in a modern browser, keeping the four runtime files (`index.html`, `rota.css`, `rota-engine.js` and `rota.js`) together. No compilation, installation, registration, database or web server is required for normal local use, subject to browser policy. The same files can be served from a static website directory.

1. Select **Load sample** to try a fictional example, or **Load TSV file** to open an existing configuration. The [summer 1987](test/cpp-test/summer_1987.tsv) and [spring 1988](test/cpp-test/spring_1988.tsv) configurations can be loaded in either modern implementation.
2. To start from scratch, select **New configuration**. Enter the report title and inclusive start/end dates in `DD-MM-YYYY` format (for example, `08-12-2026`). Enter staff in initial rotation order and bank holidays or other organisation-wide closure dates in `DD-MM-YYYY` format, one per line. Leave the holiday list blank if none apply.
3. Set the weekly left rotation. The normal default is one position (zero for a single staff member). Use zero to disable rotation. A nonzero step that does not visit every position produces an advisory warning.
4. Select **Add site**, enter its name and choose a numbered staff position or **None** for each AM and PM session. Rename or move sites without losing their allocations. Deleting a site requires confirmation and removes its visits. Staff positions retain their numeric meaning when the staff list is edited.
5. Select **Generate rota**. Correct any validation errors before generating again. The report displays dates in `DD-MM-YYYY` format, week boundaries and designated holidays.
6. Enter a configuration filename and select **Save TSV** to retain the settings for later use in either C++ or the browser. A successful load replaces the current configuration; a failed import retains it.
7. Enter the desired report filenames and select **Download text** or **Download CSV**. Select **Print report** for the browser's print dialog. Download locations and duplicate filenames are managed by the browser.

Changing the configuration invalidates the previous report; regenerate before exporting. Save the configuration before refreshing or closing the page, because unsaved settings are not persisted. Configuration and report processing take place locally in the browser. The application does not send staff or site data to a server.

The web application uses the same UTF-8 TSV configuration format and scheduling rules as C++. Dates in saved TSV configurations and downloaded text and CSV reports remain in `YYYY-MM-DD` format. The browser converts dates on import, entry and display; the on-screen and printed reports use `DD-MM-YYYY`. See the [Web Technical Specification](web/TECHNICAL_SPECIFICATION.md) for technical details. Python, Node.js and Playwright are development/test dependencies only; users do not need them.

### 4.9 Managing staff holidays and absences

ROTA generates a planned schedule from the recurring weekly visit pattern and staff rotation. The holiday list is intended for bank holidays and other organisation-wide closure dates, when all visits are to be suppressed. Do not use it to record an individual member of staff's absence.

Individual staff holidays, sickness and other absences are managed separately from rota generation. Once a rota has been generated, amend a copy of the exported text report or CSV file as required. The CSV file can be opened in a spreadsheet application to replace an absent member of staff with someone who is available, reschedule a visit or clear the affected assignment if the visit is cancelled.

The administrator is responsible for checking availability, avoiding conflicting assignments and ensuring appropriate cover when making manual amendments. These changes do not update the saved TSV configuration and are not validated by ROTA. Retain the amended report separately, as regenerating the rota from its configuration will not reproduce those amendments.

## 5. Testing and verification

### 5.1 Original regression datasets

| Case | First / last printed date | Staff | Weekday rows | Half-day assignments |
|---|---|---:|---:|---:|
| Summer 1987 | 27 Apr – 10 Jul 1987 | 8 | 55 | 176 |
| Spring 1988 | 11 Jan – 25 Mar 1988 | 8 | 55 | 176 |
| Total | | | 110 | 352 |

Both reports cover eleven complete working weeks with the standard five-site pattern. The spring report includes 29 February 1988. The initial staff order and inputs are inferred from the visible output; the original answer files have not survived. The summer report includes assignments on 4 and 25 May; these are preserved rather than retrospectively excluded. The reconstructed cases use zero holidays because none of the photographed rows is labelled `BANK HOLIDAY`.

| Test artefact | Summer 1987 | Spring 1988 |
|---|---|---|
| Reconstructed input | [Input](test/summer_1987/summer_1987_input.txt) | [Input](test/spring_1988/spring_1988_input.txt) |
| Expected report | [Text](test/summer_1987/summer_1987_expected.txt) | [Text](test/spring_1988/spring_1988_expected.txt) |
| Expected dated assignments | [CSV](original-PRIMOS/output/summer_1987_expected.csv) | [CSV](original-PRIMOS/output/spring_1988_expected.csv) |

The primary evidence is the four original photographs in [`original-PRIMOS/archive/photos/out/`](original-PRIMOS/archive/photos/out/): DSC00300–DSC00301 (spring) and DSC00302–DSC00303 (summer). The archival copies of the reconstructed inputs are stored in [`original-PRIMOS/data/`](original-PRIMOS/data/), with the text and CSV reference reports in [`original-PRIMOS/output/`](original-PRIMOS/output/). The `test/` directory contains the working fixtures for the Pascal restoration and modern implementations, including the C++ TSV configurations in `test/cpp-test/`. Keep the archival copies unchanged. The input sequences are inferred, and printer spacing has been normalised.

A separate logic model was used during recovery to compare the reconstructed inputs and expected assignments. All 110 daily records and 352 nonblank half-day assignments matched. This independent model check was not an execution test of the Pascal source, and does not establish byte-for-byte fidelity of printer output.

#### Calendar arithmetic verification

On 7 December 2026, an independent Python translation of the weekday and date-increment arithmetic in the available `rota.pas` source was checked against Python's Gregorian calendar for every valid date from 1 January 1984 to 31 December 1999.

| Check | Result |
|---|---:|
| Weekday calculations | 5,844 / 5,844 correct |
| Next-day calculations (two-digit year representation) | 5,844 / 5,844 correct |

This confirms the arithmetic over the original supported range, including leap days and month/year transitions. It does not validate input handling, the full report loop or the compiled Pascal executable. The final date increments to year `00`; this is not an assertion that the application supports the year 2000.

### 5.2 Regression test procedure for restored versions

Compile the working Free Pascal source in `pascal/`; do not edit the recovered historical source. Run the two cases interactively using the input files linked above. Use the exact title, site order, staff names and AM/PM responses in each fixture. Save each generated report separately before the next execution overwrites it. Do not overwrite an expected report.

Automated execution using redirected input remains to be verified (the `Crt` unit and screen clearing may affect it). For example, if redirection is supported and `ADVISORY.DATA` is written in the current working directory, the following commands can be used from the repository root in Windows Command Prompt:

```bat
cd pascal
rota.exe < ..\test\summer_1987\summer_1987_input.txt
copy ADVISORY.DATA output\summer_1987_actual.txt
rota.exe < ..\test\spring_1988\spring_1988_input.txt
copy ADVISORY.DATA output\spring_1988_actual.txt
```

Create `pascal/output/` first if it does not exist. If the application writes directly to `output/`, adjust the source paths of the copy commands accordingly. These commands are a proposed test procedure, not a verified automated test script.

Acceptance criteria:

- Match all dates and six half-day columns to the CSV references, including blank cells.
- Match staff rotation across all eleven weeks in each report.
- Preserve leap day and the final day of each term.
- Confirm weekly headings, separators, title and readable field alignment against the reference text and photographs.
- Explain any intentional formatting differences, such as removal of printer escape sequences.
- Run additional boundary tests before claiming the port is complete.

The historical tests have now been repeated for C++ (section 5.5) and JavaScript (section 5.6). The modern regression suites compare logical assignments across implementations and use independent historical and calendar expectations; agreement alone is not proof of correctness if they share a defect.

### 5.3 Current Free Pascal regression status (7 December 2026)

| Check | Result |
|---|---|
| Free Pascal compilation and interactive execution | Passed |
| Summer 1987 dated weekday rows | 55/55 matched (day number and weekday, in order) |
| Summer 1987 original six assignment columns | All 176 nonblank assignments matched, and all reference blank cells matched |
| Summer 1987 additional assignments | 22 unexpected AYT PM assignments in latest trial (AYT configured for both AM and PM) |
| Summer 1987 report presentation | Heading/separator alignment and exact title still require verification |
| Spring 1988 and additional boundary cases | Pending execution |

The available summer trial output was rechecked against the recovered summer CSV, excluding the additional AYT PM column: all 176 nonblank assignments and all reference blank cells match. The 22 additional assignments are outside the historical configuration. This is not a full acceptance pass. The Pascal restoration is now frozen by design; any further verification can be performed without changing its source. The modern C++ and web applications implement independent AM/PM assignments and improved report formatting; their acceptance results are recorded separately in sections 5.5 and 5.6.

### 5.4 Additional test cases

These are the original proposed test cases, not completed Pascal tests or original 1987 results. The modern C++ and JavaScript implementations have different requirements where legacy limits were removed; their completed tests are recorded in sections 5.5 and 5.6.

| Case | Intended result / investigation |
|---|---|
| Exactly five staff | Rotate last name to front on next Monday |
| Six or twenty staff | Verify rotation and array boundaries |
| Fewer than five staff | Reject standard pattern cleanly, rather than produce partial output |
| Site count 6–10 | Reject unsupported mapping or implement explicit allocation rules |
| Monday holiday | Print holiday, rotate staff and preserve heading |
| Friday holiday | Print holiday and weekly separator |
| Midweek start/end | Include both endpoints with correct headings |
| Weekend dates | Omit ordinary weekend assignments; define weekend-holiday policy |
| Leap and non-leap February | Correct transition through February |
| Invalid date (e.g. 31 April) | Reject before processing |
| Same start/end date | Define and test intended one-day-term policy |
| Cross-year term | Compare full dates rather than months alone |
| Mixed AM/PM visits at one site | Print staff in only the required session |
| No visits at a site | Avoid unheaded blank columns |
| Maximum holiday count | Validate all eight dates and reject a ninth |
| Empty or overlong names/title; nonnumeric input | Handle invalid input safely |
| Re-enter rota | Clear prior state and replace output only as intended |

### 5.5 C++ regression and acceptance testing (8 December 2026)

Run the Python 3 regression suite from the repository root after compiling:

```bash
python test/cpp-test/test_rota.py cpp/rota.exe
```

Final Windows regression results after the readability refactoring:

| Check | Result |
|---|---|
| Automated regression tests | 23/23 passed |
| Execution time | 2.073 seconds |
| Summer 1987 | All 55 dates and 330 assignment cells matched |
| Spring 1988 | All 55 dates and 330 assignment cells matched |
| Historical assignment totals | 352 populated and 308 blank cells across both reports |
| Gregorian calendar comparison | 5,844 consecutive dates and weekday labels checked against Python |
| Additional automated tests | Passed: date limits, leap days, cross-year and midweek ranges, weekends, holidays, rotation, mixed sessions, invalid configurations, long names, CSV quoting, BOM, repeatability, overwrite protection, interactive new/edit/export, save/load and site maintenance |

Manual acceptance testing on Windows preceded the final readability refactoring. The following results were confirmed during that testing:

| Operation | Result |
|---|---|
| Load, save and reload | Passed |
| Edit period, holidays and staff | Passed |
| Rename, move, add and delete sites | Passed |
| Edit visit | Passed |
| Edit rotation | Passed: steps 1 and 2, including incomplete-cycle warning for step 2 with eight staff |
| Display configuration and generate/review | Passed |
| Export text and CSV | Passed |

New configuration creation is covered by the automated interactive test. The final refactored source passed the full regression suite; the entire manual sequence was not repeated after refactoring. No outstanding functional defects were identified by these tests. The JavaScript implementation and cross-implementation testing are now complete for the agreed scope (section 5.6).

### 5.6 JavaScript engine and browser regression and acceptance testing (8 December 2026)

The browser-independent engine is tested using Node.js and Python 3, with the compiled C++ application as the reference. The browser interface is tested using Python Playwright and Chromium. These are test tools, not application runtime dependencies.

From the repository root in Git Bash on Windows, compile the C++ reference if required (section 4.7). Install Node.js and ensure `node` is on PATH. Install the browser test dependencies once:

```bash
python -m pip install playwright
python -m playwright install chromium
```

Run both web regression suites:

```bash
python test/web-test/test_engine.py
python test/web-test/test_browser.py
```

The engine suite defaults to `cpp/rota.exe`; an alternative compiled reference executable may be supplied as a command-line argument. The browser suite starts its own temporary local HTTP server and launches Chromium automatically.

| Automated suite | Windows baseline | Final result after readability review |
|---|---|---|
| JavaScript engine | 16/16 passed in 10.322 seconds (Node.js v26.14.0) | 16/16 passed |
| Browser interface | 5/5 passed in 5.890 seconds | 5/5 passed |
| Total web tests | 21/21 passed | 21/21 passed |

The execution times above relate to the recorded pre-refactoring Windows runs. The developer confirmed that both suites passed again after the final JavaScript, HTML and CSS readability review; timings for that final run were not recorded here.

The engine tests reuse 15 engine-level C++ test cases and add a record-order/Unicode case. They compare text and CSV output byte-for-byte with the compiled C++ reference for valid test configurations, check independent historical and Gregorian calendar expectations, compare rotation warnings and invalid-input outcomes, and verify that JavaScript-saved configurations reload correctly in both implementations.

The five original automated browser tests cover:

- Mobile-width presentation and print behaviour.
- New configuration and validation.
- Save/reload and failed configuration import.
- Site maintenance and rotation.
- Historical summer 1987 and spring 1988 imports, report rendering and downloads.

A sixth browser test, `test_uk_date_interface_and_iso_exports`, covers UK date entry and display, invalid dates and periods, leap day, holiday handling, printing and ISO file export/reload. The recorded five-test browser results relate to the previous interface. Rerun the current six-test browser suite to verify the date-format change; the result of that expanded suite has not been recorded.

Both historical rotas match the original dates and all six assignment columns, including 176 populated and 154 blank cells per case (352 populated assignments in total). The historical reference files and C++ fixtures remain unchanged.

Manual browser acceptance testing preceded the final readability review. The developer confirmed successful sample generation, historical imports and exports, site rename/move/add/delete, visit maintenance, rotation, configuration save/reload, holiday and staff maintenance, period extension, conflicting-assignment and invalid-period validation, print preview and mobile presentation. The final automated regression suites passed after refactoring; the complete manual sequence was not repeated at that stage.

Combined with section 5.5, the confirmed pre-date-enhancement automated regression baseline is:

| Suite | Passed |
|---|---:|
| C++ | 23/23 |
| JavaScript engine | 16/16 |
| Browser interface | 5/5 |
| **Total** | **44/44** |

No outstanding functional defects were identified by these baseline tests. The expanded browser suite and deployed-site acceptance checks remain unconfirmed; the recorded results relate to local execution and the automated local browser test server.

## 6. Known limitations and restoration approach

### 6.1 Original implementation and transcription issues

| Area | Observation from recovered code / documentation |
|---|---|
| Site allocation | Five hardcoded mappings despite a ten-site input limit; visited entries beyond five may be unset or stale. |
| Site dependencies | Secondary site assignments depend on specific site 1 entries. No general conflict detection. |
| Staff availability | A single position per site/day; no independent staffing or availability constraints. The range check in `pr_name` is not a full configuration check. |
| AM/PM reporting | Uses weekly `hd` instead of daily `visit` when printing staff names; mixed coverage can be misrepresented. |
| No-visit site | `head` and `line` skip `hd=0`, while `chk_rota` can emit a blank field, misaligning columns. |
| Date validation | Allows impossible day/month combinations; invalid end dates may never be reached. Same-day ranges are rejected, and some valid cross-year terms are rejected by the month comparison. |
| Calendar | Two-digit year range 84–99; not a general Gregorian calendar. |
| Error handling | An invalid staff position can leave a partially written file; nonnumeric input and file I/O errors lack explicit recovery. |
| State and capacity | Fixed arrays and global variables; a new run may require more explicit initialisation. |
| Output | Fixed filename and printer-specific formatting. Exact printer control bytes are unresolved. |
| Documentation | The original `PRINT` description refers to `HD` rather than `HEAD`; script names vary between the guides and recovered copies. Original documents remain unchanged. |

These observations concern the recovered transcription and require confirmation against the original printouts and runtime tests where appropriate. They do not invalidate the two historical reports, which were generated for the established five-site configuration. Academic terms at the Polytechnic did not span calendar years, so the cross-year comparison defect was outside the intended operational requirements. The weekday and date-increment calculations themselves are correct within the original supported range, as demonstrated in section 5.1.

### 6.2 Free Pascal restoration

The separate Free Pascal version in [`pascal/rota.pas`](pascal/rota.pas) now compiles and runs. The following changes were made or reported during the restoration:

| Original Prime Pascal construct | Free Pascal adaptation |
|---|---|
| `VALUE` section | Initialised variable declarations, including individual character elements for `months` and `days` |
| `rota` array | Renamed to `rota_array` to avoid conflict with the modern program name |
| `REWRITE(f_ident,'ADVISORY.DATA')` | Separate `ASSIGN` and `REWRITE` calls |
| `PAGE` | `ClrScr` using the `Crt` unit |
| Report field widths | Fixed-width day numbers on ordinary weekday rows; adjusted heading/separator padding. Final alignment and bank holiday formatting remain unverified |

These compatibility changes were checked against the recovered original and the available Free Pascal source supplied during restoration. The source retains the original calendar and allocation algorithms. The compiler version and language mode have not been recorded, and the current local repository source has not been separately fetched or compiled in this review.

Both the original source and the working Free Pascal restoration will remain unchanged. The aim of the Pascal restoration was to recover and run the historical application, not to redesign it. Outstanding acceptance checks and known limitations remain documented; improvements belong in the new implementations.

### 6.3 C++ application — implemented

The standalone C++17 implementation in [`cpp/rota.cpp`](cpp/rota.cpp) retains the original application's purpose while removing the restrictions of its 1987 environment. It implements:

- Interactive entry, amendment, saving and loading of reusable TSV configurations.
- Longer staff and site names and dynamic collections.
- Full Gregorian dates (years 0001–9999), including valid cross-year and single-day ranges, with strict date validation.
- Configurable weekly allocations and rotation, independent AM/PM assignments and conflict detection.
- Site maintenance without source edits, including preservation of visits when renaming or moving sites.
- Formatted text reports with dynamic column widths and CSV export.
- Separate calendar, validation, scheduling, serialisation, reporting and console functions within one source file.

The historical tests, additional automated regression tests and manual acceptance results are recorded in section 5.5. The shared [Functional Specification](documents/FUNCTIONAL_SPECIFICATION.md) defines the scheduling policy; the [C++ Technical Specification](cpp/TECHNICAL_SPECIFICATION.md) documents the implementation and configuration format.

The modern application remains a deterministic rota generator, not a general-purpose scheduling or optimisation engine. Individual staff availability, annual leave, sickness, automatic substitution, in-application manual overrides and workload analysis are outside the agreed scope. The generated schedule is a planning baseline; operational amendments are made to the exported report as described in section 4.9. Name comparison is ASCII case-insensitive; text alignment for wide or combining Unicode characters is approximate. Very large configurations or date ranges may exhaust available memory.

C++ development is complete for the agreed scope and has been committed. The implementation serves as the reference for the tested JavaScript version.

### 6.4 JavaScript web application — implemented

The browser-based implementation in [`web/`](web/) retains the agreed modern functional requirements and shared TSV configuration format. It uses static HTML, CSS and JavaScript, without frameworks, external runtime libraries, a database or server-side processing of configuration data.

The application separates the scheduling engine (`rota-engine.js`) from the browser interface (`rota.js`), markup (`index.html`) and styles (`rota.css`). The interface supports configuration editing, site maintenance, file import/export, report review and printing, with responsive desktop and mobile layouts. The same scheduling engine runs in the browser and in the Node.js regression test adapter.

Both historical datasets and the additional regression cases have been tested against the C++ reference. The local browser acceptance tests and final regression results are documented in section 5.6. The [Web Technical Specification](web/TECHNICAL_SPECIFICATION.md) describes the implementation, data model and browser behaviour.

The web implementation shares the scheduling and text-formatting restrictions described in section 6.3. Large reports can also make the browser unresponsive because report rows and the rendered table are held in memory. Browser download locations, duplicate filenames, print scaling and paper size are controlled by the browser. When opening untrusted CSV data in spreadsheet software, import assignment fields as text. Save configurations before refreshing or closing the browser.

Development is complete for the agreed scope, with local acceptance of the recorded baseline. The accepted browser implementation is committed in the public GitHub repository, with GitHub Pages enabled. The Bond & Pollard website integration was reported complete by the developer; separate deployed-site acceptance results have not been recorded. The later UK date-interface regression remains unconfirmed (section 5.6).

## 7. Historical evidence and project status

### 7.1 Original material and recovery notes

| Evidence | Original / recovered artefacts |
|---|---|
| Pascal source | [Original listing](original-PRIMOS/archive/pdf/ROTA_V3_PAS.pdf), [transcription](original-PRIMOS/ROTA_V3.PAS) |
| CPL | [Compile listing](original-PRIMOS/archive/pdf/COMPILE_ROTA_CPL.pdf), [run listing](original-PRIMOS/archive/pdf/RUN_ROTA_CPL.pdf), [compile script](original-PRIMOS/CPL/COMPILE_ROTA.CPL), [run script](original-PRIMOS/CPL/RUN_ROTA.CPL) |
| Systems specification and design | [Original PDF](original-PRIMOS/archive/pdf/ROTA_SYSTEM_DOC.pdf), [DATA](original-PRIMOS/documentation/SYSDOC.DATA), [text](original-PRIMOS/documentation/SYSDOC.txt), [notes](original-PRIMOS/documentation/SYSDOC_recovery_notes.md) |
| User and maintenance instructions | [Original PDF](original-PRIMOS/archive/pdf/USER_DOC.pdf), [DATA](original-PRIMOS/documentation/USERDOC.DATA), [text](original-PRIMOS/documentation/USERDOC.txt), [notes](original-PRIMOS/documentation/USERDOC_recovery_notes.md) |
| Historical output | [Original photographs](original-PRIMOS/archive/photos/out/), [recovered output](original-PRIMOS/output/) and working fixtures in `test/` |

The systems documentation banner records a last modification of 3 June 1987 at 15:43; the user documentation banner records 5 June 1987 at 09:15. Both documents were printed in June 1987. The original paper listings remain the authoritative historical source. Whitespace, ambiguous characters, printer control codes and inferred answers require qualification; the photographs do not establish byte-identical originals.

### 7.2 Repository layout

Repository layout (key source, documentation and test files, checked against the repository tree on 13 December 2026):

```text
rota/
├── .gitignore
├── README.md
├── LICENSE
├── original-PRIMOS/
│   ├── ROTA_V3.PAS
│   ├── CPL/
│   │   ├── COMPILE_ROTA.CPL
│   │   └── RUN_ROTA.CPL
│   ├── archive/
│   │   ├── pdf/
│   │   │   ├── COMPILE_ROTA_CPL.pdf
│   │   │   ├── ROTA_SYSTEM_DOC.pdf
│   │   │   ├── ROTA_V3_PAS.pdf
│   │   │   ├── RUN_ROTA_CPL.pdf
│   │   │   └── USER_DOC.pdf
│   │   └── photos/out/
│   │       ├── DSC00300.jpg
│   │       ├── DSC00301.jpg
│   │       ├── DSC00302.jpg
│   │       └── DSC00303.jpg
│   ├── data/
│   │   ├── spring_1988_input.txt
│   │   └── summer_1987_input.txt
│   ├── documentation/
│   │   ├── SYSDOC.DATA
│   │   ├── SYSDOC.txt
│   │   ├── SYSDOC_recovery_notes.md
│   │   ├── USERDOC.DATA
│   │   ├── USERDOC.txt
│   │   └── USERDOC_recovery_notes.md
│   └── output/
│       ├── spring_1988_expected.csv
│       ├── spring_1988_expected.txt
│       ├── summer_1987_expected.csv
│       └── summer_1987_expected.txt
├── pascal/
│   └── rota.pas
├── cpp/
│   ├── compile
│   ├── rota.cpp
│   └── TECHNICAL_SPECIFICATION.md
├── documents/
│   └── FUNCTIONAL_SPECIFICATION.md
├── web/
│   ├── index.html
│   ├── rota.css
│   ├── rota-engine.js
│   ├── rota.js
│   └── TECHNICAL_SPECIFICATION.md
└── test/
    ├── cpp-test/
    │   ├── test_rota.py
    │   ├── spring_1988.tsv
    │   └── summer_1987.tsv
    ├── spring_1988/
    │   ├── spring_1988_expected.txt
    │   └── spring_1988_input.txt
    ├── summer_1987/
    │   ├── summer_1987_expected.txt
    │   └── summer_1987_input.txt
    └── web-test/
        ├── run_engine.js
        ├── test_engine.py
        └── test_browser.py
```

The repository is organised by application rather than programming language. The `original-PRIMOS/` directory is the historical baseline; `pascal/` contains the working restoration; `cpp/` contains the modern console application; `web/` contains the browser application; `documents/` contains the shared functional specification; `test/` contains historical fixtures and modern regression tests. The `.DATA` and `.txt` documentation copies are retained under their existing names.

Generated reports, compiler output, test caches, IDE files and images are omitted from this abbreviated layout. Some generated test artefacts and a Python cache file are currently tracked; they are not required runtime files. Empty directories are not tracked by Git.

### 7.3 Restoration and development checklist

**Historical recovery and Pascal restoration**

- [x] Recover Pascal source and CPL scripts.
- [x] Recover systems and user documentation.
- [x] Recover historical reports and reconstruct test inputs.
- [x] Cross-check historical assignment data using a separate model.
- [x] Organise the application-specific `rota` repository and commit the recovered files.
- [x] Create, compile and interactively run the Free Pascal-compatible version.
- [x] Compare the summer 1987 trial's original assignment columns with the historical reference.
- [x] Verify calendar arithmetic within the original year range using an independent model.
- [x] Freeze the original and restored Pascal sources.
- [x] Update the README to reflect the tracked repository structure.
- [ ] Verify uncertain transcription characters against original printouts, if required.
- [ ] Complete exact historical acceptance and boundary testing (outstanding; no further Pascal development planned).
- [ ] Tag the working Pascal baseline in Git, if not already tagged.

**Modern development**

- [x] Define the detailed C++ requirements and configuration format.
- [x] Implement the C++ application.
- [x] Reproduce both historical rotas and complete automated regression testing.
- [x] Complete manual acceptance testing of the existing-configuration workflow.
- [x] Complete C++ readability refactoring and rerun all 23 regression tests on Windows.
- [x] Update the README for the completed C++ implementation.
- [x] Update the shared Functional Specification and C++ Technical Specification for the completed C++ implementation.
- [x] Commit and freeze the completed C++ implementation.
- [x] Implement the JavaScript web application.
- [x] Complete manual browser acceptance testing, including desktop/mobile presentation and printing.
- [x] Pass all 16 JavaScript engine tests and five automated browser tests on Windows.
- [x] Review JavaScript, HTML and CSS for readability and rerun all 21 web regression tests successfully.
- [x] Update the README with the completed web implementation and operating instructions.
- [x] Finalise the shared Functional Specification and Web Technical Specification.
- [x] Commit the completed web implementation.
- [ ] Run and record the expanded six-test browser suite after the UK date-presentation enhancement.

**Publication**

- [x] Record the author’s confirmation of ownership of the original software and its MIT licensing.
- [x] Publish the repository and enable GitHub Pages.
- [x] Integrate the web application and download links into the Bond & Pollard website (developer-reported).
- [x] Add the technical article to the website (developer-reported).
- [ ] Record deployed-site acceptance checks for the website and GitHub Pages.
- [ ] Review historical staff-record privacy and anonymise public fixtures if appropriate.
- [ ] Confirm LinkedIn publication, if required.

The historical reports and fixtures contain original staff names. Review their public distribution separately from software ownership; retain the original archival evidence and use anonymised copies for public regression fixtures if appropriate. The deployed browser application uses a fictional sample and does not require historical staff data.

The project demonstrates the recovery and incremental modernisation of a complete 1987 business application, retaining its original requirements, design, implementation, operational scripts and evidence of historical use.
