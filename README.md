# ROTA V3 — Advisory Staff Rota

**Original developer:** Ian Bond  
**Developed:** June 1987, Computer Services Department, Manchester Polytechnic (now Manchester Metropolitan University)  
**Original environment:** PRIME 850 (SYSA), PRIMOS, Pascal and Command Procedure Language (CPL)  
**Recovered:** December 2026

## 1. Introduction

I wrote this application in 1987, aged 18, whilst working as a programmer at Manchester Polytechnic. The purpose was to produce the Advisory Rota for the Polytechnic's programming staff, allocating staff to advisory sessions across several sites during an academic term.

I taught myself Pascal and PRIMOS using the system help facility. My development environment consisted of an 80-column by 25-line VDU and a printer. I debugged the program by printing source listings and annotating them with a pencil.

The application generates a staff rota from interactive input, calculates dates and days of the week, rotates staff assignments each week and writes a formatted report to a text file. CPL scripts automate compilation, linking, execution and printing.

The original electronic files were reconstructed in December 2026 from photographs of the surviving printouts, with the assistance of AI. Two historical reports, from summer 1987 and spring 1988, have also been recovered. The original systems documentation is dated 1 June 1987; the Pascal listing records a last modification date of 3 June 1987 and a print date of 5 June 1987.

This README is a new functional specification, technical specification and user guide based on the recovered source and the original [systems documentation](original-PRIMOS/documentation/SYSDOC.txt) and [user documentation](original-PRIMOS/documentation/USERDOC.DATA). It is not an original 1987 document. Where the implementation differs from the stated requirements, the differences are identified rather than silently corrected.

**Restoration status (7 December 2026):** Historical source, CPL, documentation and example reports have been recovered. The transcriptions remain provisional. The [Free Pascal implementation](pascal/rota.pas) compiles and runs on Windows. The summer 1987 trial reproduces all 55 dated rows and 176 original staff assignments, but exact input reproduction and report alignment remain outstanding. The spring 1988 and boundary regression tests have not yet been run against the port. The C++ implementation is planned; its directory is currently empty.

## 2. Functional specification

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

## 3. Technical specification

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
| [`original-PRIMOS/documentation/SYSDOC.txt`](original-PRIMOS/documentation/SYSDOC.txt) | Original systems documentation transcription |
| [`original-PRIMOS/documentation/USERDOC.DATA`](original-PRIMOS/documentation/USERDOC.DATA) | Original user documentation transcription |

The original photographs and PDF listings are retained under `original-PRIMOS/archive/`. The source transcription is an archival baseline, not a modern Pascal version. The working implementations and test material are separate from this archive.

| Modern file or directory | Purpose |
|---|---|
| [`pascal/rota.pas`](pascal/rota.pas) | Free Pascal implementation, adapted from the recovered source |
| `pascal/output/` | Locally generated reports, not historical reference output |
| `cpp/` | Reserved for the planned C++ implementation |
| [`test/summer_1987/`](test/summer_1987/) | Working summer 1987 input and expected report |
| [`test/spring_1988/`](test/spring_1988/) | Working spring 1988 input and expected report |
| [`documents/`](documents/) | Supporting reference material |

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

The archival source remains under `original-PRIMOS/`. Use [`pascal/rota.pas`](pascal/rota.pas) for current development.

1. Open `pascal/rota.pas` in the Free Pascal IDE.
2. Compile using Alt+F9, then run using Ctrl+F9.
3. Enter the data as described in section 4.2. For a historical test, follow the corresponding input file under `test/`.
4. Answer N to retain the generated report and exit.
5. Open `ADVISORY.DATA` in a fixed-width text editor to review the report. The original filename is retained; the current repository has a `pascal/output/` directory for generated reports. Check the working directory if the file is not there.

The PRIMOS `LF` and `SPOOL` commands are not required on Windows. The report can be viewed or printed using a normal text editor.

If the Free Pascal command-line compiler is on PATH, an alternative build from the repository root is:

```bat
cd pascal
fpc rota.pas
rota.exe
```

Compilation and interactive execution have been confirmed in the Free Pascal IDE. The command-line build above has not been independently tested, and the installed compiler version and language mode have not yet been recorded.

### 4.6 Viewing the historical results

The recovered reports can be read without installing a compiler. See the text and CSV fixtures in section 5. These are the historical reference data, not the current application output.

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

The primary evidence is the four original photographs in [`original-PRIMOS/archive/photos/out/`](original-PRIMOS/archive/photos/out/): DSC00300–DSC00301 (spring) and DSC00302–DSC00303 (summer). The archival copies of the reconstructed inputs are stored in [`original-PRIMOS/data/`](original-PRIMOS/data/), with the text and CSV reference reports in [`original-PRIMOS/output/`](original-PRIMOS/output/). The `test/` directory contains the working input and text fixtures for the two implementations. Keep the archival copies unchanged. The input sequences are inferred, and printer spacing has been normalised.

A separate logic model was used to compare the reconstructed inputs and expected assignments. All 110 daily records and 352 nonblank half-day assignments matched. This independent model check was not an execution test of the Pascal source, and does not establish byte-for-byte fidelity of printer output.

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

Repeat the same tests for the C++ implementation. Compare the two implementations on additional inputs as well as the historical fixtures; agreement alone is not proof of correctness if both share a defect.

### 5.3 Current Free Pascal regression status (7 December 2026)

| Check | Result |
|---|---|
| Free Pascal compilation and interactive execution | Passed |
| Summer 1987 dated weekday rows | 55/55 matched (day number and weekday, in order) |
| Summer 1987 original six assignment columns | All 176 nonblank assignments matched, and all reference blank cells matched |
| Summer 1987 additional assignments | 22 unexpected AYT PM assignments in latest trial (AYT configured for both AM and PM) |
| Summer 1987 report presentation | Heading/separator alignment and exact title still require verification |
| Spring 1988 and additional boundary cases | Pending execution |

The latest trial output was compared with the recovered summer CSV, allowing for the additional AYT PM column. This confirms the original assignment pattern on that dataset, but is not a full acceptance pass. Repeat using AYT AM only on Tuesday and Thursday and the exact historical title. Correct and verify the remaining presentation differences.

### 5.4 Additional test cases

These are proposed tests, not completed tests or original 1987 results.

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

These observations concern the recovered transcription and require confirmation against the original printouts and runtime tests where appropriate. They do not invalidate the two historical reports, which were generated for the established five-site configuration.

### 6.2 Free Pascal restoration

The separate Free Pascal version in [`pascal/rota.pas`](pascal/rota.pas) now compiles and runs. The following changes were made or reported during the restoration:

| Original Prime Pascal construct | Free Pascal adaptation |
|---|---|
| `VALUE` section | Initialised variable declarations, including individual character elements for `months` and `days` |
| `rota` array | Renamed to `rota_array` to avoid conflict with the modern program name |
| `REWRITE(f_ident,'ADVISORY.DATA')` | Separate `ASSIGN` and `REWRITE` calls |
| `PAGE` | `ClrScr` using the `Crt` unit |
| Report field widths | Fixed-width day numbers and adjusted heading/separator padding; final alignment remains to be verified |

These changes are recorded from the porting discussion and observed output; the latest working source has not been independently reviewed here. Record the compiler version and language mode, and confirm the final formatting and printer-control treatment against the actual working source.

Preserve historical date semantics and allocation behaviour for the initial regression milestone. Any corrections to date validation, unsupported site handling or AM/PM rendering should be separate, documented changes with their own tests. A Windows batch script can later replace the compile and run CPL scripts without claiming to emulate the PRIMOS spooler.

### 6.3 C++ migration

Port the verified behaviour first. Subsequently consider representing staff, dates, site requirements and assignments using explicit types and dynamic collections; separating calendar, allocation and presentation logic; and replacing the hardcoded allocation matrix with configuration. Use full calendar dates for modern operation, test invalid input, and keep historical acceptance fixtures available. The exact design and scope of any general scheduling engine remain to be agreed.

Follow incremental development: preserve, compile, test, port, test again, then refactor. Do not combine historical recovery with unreviewed algorithm changes.

## 7. Historical evidence and project status

### 7.1 Original material and recovery notes

| Evidence | Original / recovered artefacts |
|---|---|
| Pascal source | [Original listing](original-PRIMOS/archive/pdf/ROTA_V3_PAS.pdf), [transcription](original-PRIMOS/ROTA_V3.PAS) |
| CPL | [Compile listing](original-PRIMOS/archive/pdf/COMPILE_ROTA_CPL.pdf), [run listing](original-PRIMOS/archive/pdf/RUN_ROTA_CPL.pdf), [compile script](original-PRIMOS/CPL/COMPILE_ROTA.CPL), [run script](original-PRIMOS/CPL/RUN_ROTA.CPL) |
| Systems specification and design | [Original PDF](original-PRIMOS/archive/pdf/ROTA_SYSTEM_DOC.pdf), [transcription](original-PRIMOS/documentation/SYSDOC.txt), [notes](original-PRIMOS/documentation/SYSDOC_recovery_notes.md) |
| User and maintenance instructions | [Original PDF](original-PRIMOS/archive/pdf/USER_DOC.pdf), [transcription](original-PRIMOS/documentation/USERDOC.DATA), [notes](original-PRIMOS/documentation/USERDOC_recovery_notes.md) |
| Historical output | [Original photographs](original-PRIMOS/archive/photos/out/), [recovered output](original-PRIMOS/output/) and working fixtures in `test/` |

The systems documentation banner records a last modification of 3 June 1987 at 15:43; the user documentation banner records 5 June 1987 at 09:15. Both documents were printed in June 1987. The original paper listings remain the authoritative historical source. Whitespace, ambiguous characters, printer control codes and inferred answers require qualification; the photographs do not establish byte-identical originals.

### 7.2 Repository layout

```text
rota/
├── README.md
├── documents/                    Supporting reference material
├── original-PRIMOS/              Historical baseline — preserve unchanged
│   ├── ROTA_V3.PAS
│   ├── CPL/
│   │   ├── COMPILE_ROTA.CPL
│   │   └── RUN_ROTA.CPL
│   ├── archive/
│   │   ├── pdf/                  Original PDF listings
│   │   └── photos/out/           Original report photographs
│   ├── data/                     Reconstructed input files
│   ├── documentation/            Recovered systems and user documentation
│   └── output/                   Recovered reports (TXT and CSV)
├── pascal/
│   ├── rota.pas                  Working Free Pascal source
│   └── output/                   Generated reports (local)
├── cpp/                          Planned C++ implementation (empty)
└── test/
    ├── spring_1988/
    │   ├── spring_1988_input.txt
    │   └── spring_1988_expected.txt
    └── summer_1987/
        ├── summer_1987_input.txt
        └── summer_1987_expected.txt
```

The repository is organised by application rather than programming language. Both modern implementations use the same historical fixtures in `test/`. The original PRIMOS source, scripts, recovered documentation and reference output are kept separate from the working versions.

The layout excludes transient compiler files, IDE backups, executables and generated reports from the intended source-controlled baseline. A root `.gitignore` and `CHANGELOG.md` are recommended; they were not present in the supplied staged-file listing. Empty directories such as `cpp/` are not tracked by Git until they contain a file.

### 7.3 Restoration checklist

- [x] Recover Pascal source and CPL scripts.
- [x] Recover systems and user documentation.
- [x] Recover historical reports and reconstruct test inputs.
- [x] Cross-check historical assignment data using a separate model.
- [x] Consolidate historical archive and write modern README.
- [ ] Verify uncertain characters against original paper printouts.
- [x] Organise the application-specific `rota` repository.
- [ ] Complete staging housekeeping and commit the archival baseline to `rota`.
- [x] Create, compile and interactively run Free Pascal-compatible version.
- [x] Compare the summer 1987 trial's original assignment columns with the historical reference.
- [ ] Complete the exact summer 1987 regression test, including input and presentation corrections.
- [ ] Execute spring 1988 and boundary regression tests.
- [ ] Commit and tag the verified Free Pascal baseline.
- [ ] Port to C++ and compare behaviour.
- [ ] Review institutional ownership, publication permissions and staff privacy.
- [ ] Publish approved downloads, blog article and LinkedIn post.

Keep the archive intact and private until publication rights have been reviewed. The summer report includes original colleagues' names; use an anonymised copy for public regression fixtures if appropriate. No licence is asserted over historical employer-developed code by this README.

The project demonstrates the recovery and incremental modernisation of a complete 1987 business application, retaining its original requirements, design, implementation, operational scripts and evidence of historical use.
