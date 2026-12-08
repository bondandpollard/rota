/*
 * ROTA - Staff Rota Generator
 *
 * Modernisation of the advisory rota program originally written by Ian Bond
 * at Manchester Polytechnic in 1987 using Pascal on PRIMOS.
 *
 * Generates staff rotas for an inclusive date range using a configurable
 * weekly pattern of site visits, independent AM/PM assignments and weekly
 * staff rotation. Holidays suppress normal assignments.
 *
 * The console interface allows configurations to be entered, amended, saved
 * and reloaded. The program validates the configuration, detects simultaneous
 * assignments and produces formatted text and CSV reports. Reports can also
 * be generated directly from a saved configuration using --generate.
 *
 * Modern C++ implementation developed in December 2026 with AI assistance.
 * C++17; standard library only. See TECHNICAL_SPECIFICATION.md for details.
 */
#include <algorithm>
#include <array>
#include <charconv>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <system_error>
#include <vector>

namespace fs = std::filesystem;
using namespace std;
const array<string, 7> days = {"MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN"};
const array<string, 2> sessions = {"AM", "PM"};

// Gregorian calendar: 0001-01-01 is Monday, ordinal zero.
struct Date {
    int year = 1;
    int month = 1;
    int day = 1;
};

// Compare dates chronologically: year first, then month, then day.
bool operator<(Date a, Date b) {
    return tie(a.year, a.month, a.day) < tie(b.year, b.month, b.day);
}

bool operator==(Date a, Date b) {
    return tie(a.year, a.month, a.day) == tie(b.year, b.month, b.day);
}

// A year divisible by four is a leap year, except century years
// (divisible by 100), which must also be divisible by 400.
// For example, 1900 and 2100 are not leap years; 2000 is.
bool leap(int year) {
    return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
}

// Precondition: month must be in the range 1 to 12.
int monthDays(int year, int month) {
    static const int lengths[] = {
        31, 28, 31, 30, 31, 30,
        31, 31, 30, 31, 30, 31
    };

    // February has one additional day in a leap year.
    return lengths[month - 1] + (month == 2 && leap(year));
}

bool validDate(Date date) {
    // Short-circuit evaluation ensures the month is valid before indexing
    // the month-length array in monthDays().
    return date.year >= 1 &&
           date.year <= 9999 &&
           date.month >= 1 &&
           date.month <= 12 &&
           date.day >= 1 &&
           date.day <= monthDays(date.year, date.month);
}

// Remove surrounding ASCII spaces, but preserve spaces within the text.
string trim(const string& text) {
    size_t first = text.find_first_not_of(' ');
    if (first == string::npos) {
        return "";
    }

    size_t last = text.find_last_not_of(' ');
    return text.substr(first, last - first + 1);
}

// Fold ASCII letters only; preserve non-ASCII bytes and punctuation.
string toLowerAscii(string text) {
    for (char& character : text) {
        if (character >= 'A' && character <= 'Z') {
            character = char(character - 'A' + 'a');
        }
    }
    return text;
}

// Require the entire string to represent an integer. Reject overflow,
// empty input, leading whitespace and any unconverted characters.
int parseInteger(const string& text) {
    int value = 0;
    auto result = from_chars(text.data(), text.data() + text.size(), value);

    if (text.empty() || result.ec != errc() ||
        result.ptr != text.data() + text.size()) {
        throw runtime_error("Expected an integer: " + text);
    }
    return value;
}

// Require exactly four year digits, two month digits and two day digits.
Date parseDate(const string& text) {
    if (text.size() != 10 || text[4] != '-' || text[7] != '-') {
        throw runtime_error("Expected YYYY-MM-DD: " + text);
    }

    for (size_t index = 0; index < text.size(); ++index) {
        if (index != 4 && index != 7 &&
            (text[index] < '0' || text[index] > '9')) {
            throw runtime_error("Invalid date: " + text);
        }
    }

    Date date{
        parseInteger(text.substr(0, 4)),
        parseInteger(text.substr(5, 2)),
        parseInteger(text.substr(8, 2))
    };
    if (!validDate(date)) {
        throw runtime_error("Invalid date: " + text);
    }
    return date;
}

// Format dates consistently for configuration files and both report types.
string formatDate(Date date) {
    ostringstream out;
    out << setfill('0') << setw(4) << date.year << '-'
        << setw(2) << date.month << '-' << setw(2) << date.day;
    return out.str();
}

// Count elapsed days since 1 January 0001 (Monday, ordinal zero).
// The caller must supply a valid Gregorian date.
int ordinal(Date date) {
    int completedYears = date.year - 1;

    // Count completed years and their Gregorian leap days.
    int elapsedDays = 365 * completedYears
                    + completedYears / 4
                    - completedYears / 100
                    + completedYears / 400;

    // Add completed months and days in the current year.
    for (int month = 1; month < date.month; ++month) {
        elapsedDays += monthDays(date.year, month);
    }
    elapsedDays += date.day - 1;
    return elapsedDays;
}

// Monday = 0, Sunday = 6.
int weekday(Date date) {
    return ordinal(date) % 7;
}

// Advance one day, rolling over months and years as required.
// The caller must not advance beyond 31 December 9999.
Date nextDate(Date date) {
    ++date.day;
    if (date.day > monthDays(date.year, date.month)) {
        date.day = 1;
        ++date.month;
        if (date.month > 12) {
            date.month = 1;
            ++date.year;
        }
    }
    return date;
}

// Configuration and generated report data.
struct Site {
    string name;
    // Monday to Sunday, AM and PM. Zero = no visit; otherwise a
    // one-based position in the initial staff list.
    array<array<int, 2>, 7> visits{};
};

struct Config {
    string title;
    Date start;
    Date end;
    set<Date> holidays;
    vector<string> staff;
    vector<Site> sites;
    int rotation = 1;
};

struct Column {
    size_t site;    // Zero-based site index.
    int session;    // AM = 0, PM = 1.
    string label;
};

struct Row {
    Date date;
    bool holiday;
    vector<string> names;    // Resolved assignments in report column order.
};

struct Report {
    string title;
    vector<Column> columns;
    vector<Row> rows;
};

// Names and titles cannot be blank or contain ASCII control characters.
void checkName(const string& name, const string& kind) {
    if (trim(name).empty()) {
        throw runtime_error(kind + " must not be blank");
    }
    for (unsigned char character : name) {
        if (character < 32 || character == 127) {
            throw runtime_error(kind + " contains a control character");
        }
    }
}

// Validate a complete configuration before saving or generating a report.
void validate(const Config& config) {
    checkName(config.title, "Title");
    if (!validDate(config.start) || !validDate(config.end) || config.end < config.start) {
        throw runtime_error("Invalid period: end must not precede start");
    }

    for (Date date : config.holidays) {
        if (!validDate(date) || date < config.start || config.end < date) {
            throw runtime_error("Holiday outside period: " + formatDate(date));
        }
    }
    if (config.staff.empty() || config.sites.empty()) {
        throw runtime_error("At least one staff member and site are required");
    }

    // Staff names and site names must be unique within their own lists.
    set<string> names;
    for (const auto& name : config.staff) {
        checkName(name, "Staff name");
        if (!names.insert(toLowerAscii(trim(name))).second) {
            throw runtime_error("Duplicate staff name: " + name);
        }
    }
    names.clear();
    for (const auto& site : config.sites) {
        checkName(site.name, "Site name");
        if (!names.insert(toLowerAscii(trim(site.name))).second) {
            throw runtime_error("Duplicate site name: " + site.name);
        }
    }

    if (config.rotation < 0 || size_t(config.rotation) >= config.staff.size()) {
        throw runtime_error("Rotation must be between zero and staff count minus one");
    }

    // A staff position may occur only once per weekday and session.
    // Rotation preserves this property because it only permutes the staff.
    bool hasVisit = false;
    for (int dayIndex = 0; dayIndex < 7; ++dayIndex) {
        for (int sessionIndex = 0; sessionIndex < 2; ++sessionIndex) {
            set<int> occupied;
            for (const auto& site : config.sites) {
                int staffPosition = site.visits[dayIndex][sessionIndex];
                if (staffPosition < 0 || size_t(staffPosition) > config.staff.size()) {
                    throw runtime_error("Invalid staff position at " + site.name + " " +
                                        days[dayIndex] + " " + sessions[sessionIndex]);
                }
                if (staffPosition != 0) {
                    hasVisit = true;
                    if (!occupied.insert(staffPosition).second) {
                        throw runtime_error("Conflicting assignment: position " +
                                            to_string(staffPosition) + " on " +
                                            days[dayIndex] + " " + sessions[sessionIndex]);
                    }
                }
            }
        }
    }
    if (!hasVisit) {
        throw runtime_error("At least one visit is required");
    }
}

// For a nonzero rotation step, all positions are visited only when the
// staff count and rotation step are coprime (greatest common divisor = 1).
string rotationWarning(const Config& config) {
    if (config.rotation > 0 && gcd(config.staff.size(), size_t(config.rotation)) > 1) {
        return "Rotation does not visit every staff position in a complete cycle.";
    }
    return "";
}

// Split a TSV record, retaining empty fields, including a final empty field.
vector<string> split(const string& text) {
    vector<string> fields;
    size_t start = 0;
    for (;;) {
        size_t end = text.find('\t', start);
        if (end == string::npos) {
            fields.push_back(text.substr(start));
            return fields;
        }
        fields.push_back(text.substr(start, end - start));
        start = end + 1;
    }
}

int indexOf(const string& text, const array<string, 7>& values) {
    auto found = find(values.begin(), values.end(), text);
    if (found == values.end()) {
        throw runtime_error("Invalid weekday: " + text);
    }
    return int(found - values.begin());
}

int sessionOf(const string& text) {
    if (text == "AM") {
        return 0;
    }
    if (text == "PM") {
        return 1;
    }
    throw runtime_error("Invalid session: " + text);
}

// Shared TSV configuration. Parse and validate before replacing a draft.
Config loadConfig(const fs::path& path) {
    ifstream in(path);
    if (!in) {
        throw runtime_error("Cannot open configuration: " + path.string());
    }

    Config config;
    string line;
    size_t lineNumber = 0;
    set<string> seen;
    // Keep visit records until every site has been read. Records may appear
    // in any order; retain line numbers for useful validation errors.
    vector<tuple<int, int, int, int, size_t>> visits;

    while (getline(in, line)) {
        ++lineNumber;
        // Accept CRLF line endings and an optional UTF-8 BOM on the header.
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (lineNumber == 1) {
            if (line.compare(0, 3, "\xEF\xBB\xBF") == 0) {
                line.erase(0, 3);
            }
            if (line != "ROTA\t1") {
                throw runtime_error("Invalid configuration header");
            }
            continue;
        }
        if (line.empty()) {
            continue;
        }

        auto fields = split(line);
        string key = fields[0];
        try {
            if (key == "visit") {
                if (fields.size() != 5) {
                    throw runtime_error("visit requires four fields");
                }
                int siteNumber = parseInteger(fields[1]);
                int staffPosition = parseInteger(fields[4]);
                if (siteNumber <= 0 || staffPosition <= 0) {
                    throw runtime_error("Visit indices must be positive");
                }
                visits.emplace_back(siteNumber, indexOf(fields[2], days),
                                    sessionOf(fields[3]), staffPosition, lineNumber);
            } else {
                if (fields.size() != 2) {
                    throw runtime_error("Expected one value for " + key);
                }
                string value = trim(fields[1]);

                // The four scalar fields must each occur exactly once.
                if (key == "title" || key == "start" || key == "end" || key == "rotation") {
                    if (!seen.insert(key).second) {
                        throw runtime_error("Repeated field: " + key);
                    }
                    if (key == "title") {
                        config.title = value;
                    } else if (key == "start") {
                        config.start = parseDate(value);
                    } else if (key == "end") {
                        config.end = parseDate(value);
                    } else {
                        config.rotation = parseInteger(value);
                    }
                } else if (key == "staff") {
                    config.staff.push_back(value);
                } else if (key == "site") {
                    config.sites.push_back(Site{value, {}});
                } else if (key == "holiday") {
                    config.holidays.insert(parseDate(value));
                } else {
                    throw runtime_error("Unknown record: " + key);
                }
            }
        } catch (const exception& e) {
            throw runtime_error("Line " + to_string(lineNumber) + ": " + e.what());
        }
    }
    if (in.bad()) {
        throw runtime_error("Error reading configuration");
    }
    if (lineNumber == 0 || seen.size() != 4) {
        throw runtime_error("Missing header, title, start, end or rotation");
    }

    // Resolve the one-based site numbers against the completed site list.
    for (const auto& [siteNumber, dayIndex, sessionIndex, staffPosition, sourceLine] : visits) {
        if (size_t(siteNumber) > config.sites.size()) {
            throw runtime_error("Line " + to_string(sourceLine) + ": Invalid site index");
        }
        int& slot = config.sites[size_t(siteNumber - 1)].visits[dayIndex][sessionIndex];
        if (slot != 0) {
            throw runtime_error("Line " + to_string(sourceLine) + ": Duplicate visit");
        }
        slot = staffPosition;
    }
    validate(config);
    return config;
}

// Save the initial staff order and only nonzero visits in the weekly pattern.
void saveConfig(ostream& out, const Config& config) {
    validate(config);
    out << "ROTA\t1\ntitle\t" << config.title
        << "\nstart\t" << formatDate(config.start)
        << "\nend\t" << formatDate(config.end)
        << "\nrotation\t" << config.rotation << '\n';

    for (const auto& name : config.staff) {
        out << "staff\t" << name << '\n';
    }
    for (const auto& site : config.sites) {
        out << "site\t" << site.name << '\n';
    }
    for (Date date : config.holidays) {
        out << "holiday\t" << formatDate(date) << '\n';
    }
    for (size_t siteIndex = 0; siteIndex < config.sites.size(); ++siteIndex) {
        for (int dayIndex = 0; dayIndex < 7; ++dayIndex) {
            for (int sessionIndex = 0; sessionIndex < 2; ++sessionIndex) {
                int staffPosition = config.sites[siteIndex].visits[dayIndex][sessionIndex];
                if (staffPosition != 0) {
                    out << "visit\t" << siteIndex + 1 << '\t' << days[dayIndex]
                        << '\t' << sessions[sessionIndex] << '\t' << staffPosition << '\n';
                }
            }
        }
    }
}

// Generate a fresh report without changing the configuration or staff order.
// The allocation matrix is constant; only the staff offset changes.
Report generate(const Config& config) {
    validate(config);
    Report report{config.title, {}, {}};

    // Include only site/session columns with at least one weekly visit.
    for (size_t siteIndex = 0; siteIndex < config.sites.size(); ++siteIndex) {
        const Site& site = config.sites[siteIndex];
        for (int sessionIndex = 0; sessionIndex < 2; ++sessionIndex) {
            bool used = false;
            for (int dayIndex = 0; dayIndex < 7; ++dayIndex) {
                if (site.visits[dayIndex][sessionIndex] != 0) {
                    used = true;
                    break;
                }
            }
            if (used) {
                report.columns.push_back({siteIndex, sessionIndex,
                                          site.name + "_" + sessions[sessionIndex]});
            }
        }
    }

    size_t offset = 0;
    for (Date date = config.start; ; date = nextDate(date)) {
        int dayIndex = weekday(date);

        // Rotate on each Monday except the first date, even on holidays.
        if (dayIndex == 0 && !(date == config.start)) {
            offset = (offset + size_t(config.rotation)) % config.staff.size();
        }

        bool holiday = config.holidays.count(date) != 0;
        bool hasVisit = false;
        Row row{date, holiday, {}};
        for (const auto& column : report.columns) {
            int staffPosition = config.sites[column.site].visits[dayIndex][column.session];
            string name;
            if (staffPosition != 0) {
                hasVisit = true;
                if (!holiday) {
                    // Convert the one-based position to a zero-based staff index.
                    size_t staffIndex = (offset + size_t(staffPosition - 1)) % config.staff.size();
                    name = config.staff[staffIndex];
                }
            }
            row.names.push_back(name);
        }

        // Print all weekdays, plus weekends with visits or holidays.
        if (dayIndex < 5 || hasVisit || holiday) {
            report.rows.push_back(move(row));
        }
        // The end date is inclusive; do not increment beyond it.
        if (date == config.end) {
            break;
        }
    }
    return report;
}

// Both report formats consume the same resolved assignment rows.
// CSV fields with commas, quotes or line breaks must be quoted, with
// embedded quotation marks doubled.
string csv(string text) {
    if (text.find_first_of(",\"\r\n") == string::npos) {
        return text;
    }
    string escaped = "\"";
    for (char character : text) {
        if (character == '"') {
            escaped += '"';
        }
        escaped += character;
    }
    return escaped + '"';
}

void writeCsv(ostream& out, const Report& report) {
    out << "date";
    for (const auto& column : report.columns) {
        out << ',' << csv(column.label);
    }
    out << ",status\n";

    for (const auto& row : report.rows) {
        out << formatDate(row.date);
        for (const auto& name : row.names) {
            out << ',' << csv(name);
        }
        out << ',' << (row.holiday ? "BANK HOLIDAY" : "") << '\n';
    }
}

// Approximate display width by counting UTF-8 code points, not bytes.
// Continuation bytes begin with binary 10. Wide and combining characters
// may still have different display widths in particular terminals.
size_t width(const string& text) {
    size_t count = 0;
    for (unsigned char character : text) {
        if ((character & 0xC0) != 0x80) {
            ++count;
        }
    }
    return count;
}

// Pad to the requested width; the caller has already measured every cell.
string pad(const string& text, size_t columnWidth) {
    return text + string(columnWidth - width(text), ' ');
}

void writeText(ostream& out, const Report& report) {
    // Measure the headings and all names before writing any rows.
    vector<size_t> widths;
    for (const auto& column : report.columns) {
        widths.push_back(width(column.label));
    }
    for (const auto& row : report.rows) {
        for (size_t index = 0; index < widths.size(); ++index) {
            widths[index] = max(widths[index], width(row.names[index]));
        }
    }

    const string dateHeading = "Date        Day  ";
    const string holidayLabel = "BANK HOLIDAY";
    size_t length = dateHeading.size() + holidayLabel.size();
    for (size_t columnWidth : widths) {
        length += columnWidth + 2;
    }
    const string separator(length, '-');

    out << report.title << "\n\n" << dateHeading;
    for (size_t index = 0; index < widths.size(); ++index) {
        out << pad(report.columns[index].label, widths[index]) << "  ";
    }
    out << "Status\n" << separator << '\n';

    // The ordinal divided by seven identifies a Monday-based week.
    int lastWeek = -1;
    for (const auto& row : report.rows) {
        int week = ordinal(row.date) / 7;
        if (lastWeek != -1 && week != lastWeek) {
            out << separator << '\n';
        }
        lastWeek = week;

        out << formatDate(row.date) << "  " << days[weekday(row.date)] << "  ";
        for (size_t index = 0; index < widths.size(); ++index) {
            out << pad(row.names[index], widths[index]) << "  ";
        }
        out << (row.holiday ? holidayLabel : "") << '\n';
    }
}

// Console user interface and file handling.

// Signal end of console input separately from validation errors.
// This is deliberately not derived from std::exception: the input
// retry loops must allow it to propagate to interactive(), which exits.
struct EndInput {};

// Display a prompt and read a complete line, trimming surrounding spaces.
string ask(const string& prompt) {
    cout << prompt;
    string text;

    if (!getline(cin, text)) {
        throw EndInput{};
    }

    return trim(text);
}

// Repeat the prompt until the user enters an integer in the permitted range.
int askInt(const string& prompt, int low, int high) {
    for (;;) {
        try {
            int value = parseInteger(ask(prompt));

            if (value < low || value > high) {
                throw runtime_error("Value outside permitted range");
            }

            return value;
        } catch (const exception& e) {
            cout << "Error: " << e.what() << '\n';
        }
    }
}

// Repeat the prompt until a valid calendar date is entered.
Date askDate(const string& prompt) {
    for (;;) {
        try {
            return parseDate(ask(prompt));
        } catch (const exception& e) {
            cout << "Error: " << e.what() << '\n';
        }
    }
}

// Repeat the prompt until a valid nonblank name or title is entered.
string askName(const string& prompt) {
    for (;;) {
        try {
            string name = ask(prompt);
            checkName(name, "Name/title");
            return name;
        } catch (const exception& e) {
            cout << "Error: " << e.what() << '\n';
        }
    }
}

// Collect and validate the new period before modifying the configuration.
void editPeriod(Config& config) {
    string title = askName("Title: ");
    Date start = askDate("Start (YYYY-MM-DD): ");
    Date end = askDate("End (YYYY-MM-DD): ");

    if (end < start) {
        throw runtime_error("End precedes start");
    }

    config.title = title;
    config.start = start;
    config.end = end;
}

// Replace the holiday list only after all entered dates have been validated.
// A set keeps the dates in chronological order and removes duplicates.
void editHolidays(Config& config) {
    set<Date> holidays;
    cout << "Enter holiday dates; blank to finish.\n";

    for (;;) {
        string text = ask("Holiday: ");
        if (text.empty()) {
            break;
        }

        Date date = parseDate(text);
        if (date < config.start || config.end < date) {
            throw runtime_error("Holiday outside period");
        }

        holidays.insert(date);
    }

    config.holidays = move(holidays);
}

// Read an ordered list of staff or site names. Preserve the original
// spelling but use ASCII case folding to detect duplicate names.
vector<string> askNames(const string& kind) {
    vector<string> names;
    set<string> seen;
    cout << "Enter " << kind << " names in order; blank to finish.\n";

    for (;;) {
        string name = ask(kind + ": ");
        if (name.empty()) {
            break;
        }

        checkName(name, kind);
        if (!seen.insert(toLowerAscii(name)).second) {
            throw runtime_error("Duplicate name: " + name);
        }

        names.push_back(name);
    }

    if (names.empty()) {
        throw runtime_error("At least one " + kind + " required");
    }

    return names;
}

// Display site numbers using the same order as the report columns.
void siteList(const Config& config) {
    for (size_t index = 0; index < config.sites.size(); ++index) {
        cout << index + 1 << ". " << config.sites[index].name << '\n';
    }
}

// The selected site is excluded when checking a proposed new name.
// For a new site, pass config.sites.size() so nothing is excluded.
void checkSiteName(const Config& config, const string& name, size_t excludedIndex) {
    checkName(name, "Site name");
    for (size_t index = 0; index < config.sites.size(); ++index) {
        if (index != excludedIndex &&
            toLowerAscii(trim(config.sites[index].name)) == toLowerAscii(name)) {
            throw runtime_error("Duplicate site name: " + name);
        }
    }
}

// Each Site owns its weekly allocation matrix. Rename and move the
// existing Site rather than constructing a replacement and losing visits.
void editSites(Config& config) {
    for (;;) {
        try {
            cout << "\nEdit sites\n";
            siteList(config);
            cout << "1 Rename site\n"
                 << "2 Add site\n"
                 << "3 Delete site\n"
                 << "4 Move site\n"
                 << "Q Return to main menu\n";

            string choice = toLowerAscii(ask("Site option: "));
            if (choice == "q") {
                return;
            }

            if (choice == "2") {
                string name = askName("New site name: ");
                checkSiteName(config, name, config.sites.size());
                config.sites.push_back(Site{name, {}});
                continue;
            }

            if (choice != "1" && choice != "3" && choice != "4") {
                cout << "Unknown option.\n";
                continue;
            }

            if (config.sites.empty()) {
                throw runtime_error("Add a site first");
            }

            int siteNumber = askInt("Site number: ", 1, int(config.sites.size()));
            size_t index = size_t(siteNumber - 1);

            if (choice == "1") {
                string name = askName("New site name: ");
                checkSiteName(config, name, index);
                config.sites[index].name = name;
            } else if (choice == "3") {
                if (config.sites.size() == 1) {
                    throw runtime_error("At least one site required; add another site first");
                }

                // Deleting a site also deletes all its weekly allocations.
                string answer = ask("Delete " + config.sites[index].name +
                                    " and its visit allocations? (y/N): ");
                if (toLowerAscii(answer) == "y") {
                    config.sites.erase(config.sites.begin() + index);
                }
            } else {
                int newPosition = askInt("New position: ", 1, int(config.sites.size()));
                size_t destination = size_t(newPosition - 1);

                // Move the complete Site, retaining its name and visits.
                // After removal, insert at the requested final position.
                Site site = move(config.sites[index]);
                config.sites.erase(config.sites.begin() + index);
                config.sites.insert(config.sites.begin() + destination, move(site));
            }
        } catch (const exception& e) {
            cout << "Error: " << e.what() << '\n';
        }
    }
}

// A rotation of zero leaves the staff order unchanged. The default is
// one position per week, except when only one staff member exists.
void editRotation(Config& config) {
    if (config.staff.empty()) {
        throw runtime_error("Enter staff first");
    }

    int defaultRotation = config.staff.size() > 1 ? 1 : 0;
    string text = ask("Weekly left rotation [default " +
                      to_string(defaultRotation) + "]: ");
    int rotation = text.empty() ? defaultRotation : parseInteger(text);

    if (rotation < 0 || size_t(rotation) >= config.staff.size()) {
        throw runtime_error("Invalid rotation step");
    }

    config.rotation = rotation;
}

// Display staff positions using the one-based numbering entered by the user.
void staffList(const Config& config) {
    for (size_t index = 0; index < config.staff.size(); ++index) {
        cout << index + 1 << ". " << config.staff[index] << '\n';
    }
}

// Amend one session in a site's weekly allocation matrix.
void editVisit(Config& config) {
    if (config.sites.empty() || config.staff.empty()) {
        throw runtime_error("Enter sites and staff first");
    }

    for (size_t index = 0; index < config.sites.size(); ++index) {
        cout << index + 1 << ". " << config.sites[index].name << '\n';
    }

    int siteNumber = askInt("Site number: ", 1, int(config.sites.size()));
    int dayIndex = indexOf(ask("Day (MON-SUN): "), days);
    int sessionIndex = sessionOf(ask("Session (AM/PM): "));

    staffList(config);
    int staffPosition = askInt("Staff position (0 = none): ",
                               0, int(config.staff.size()));

    // The site number entered by the user is one-based; the vector is
    // zero-based. Staff positions remain one-based, with zero for no visit.
    config.sites[size_t(siteNumber - 1)].visits[dayIndex][sessionIndex] = staffPosition;
}

// Build a new configuration separately from the current configuration.
Config newConfig() {
    Config config;
    editPeriod(config);
    editHolidays(config);
    config.staff = askNames("Staff");
    // A new configuration has no existing sites or visits to preserve.
    for (const auto& name : askNames("Site")) {
        config.sites.push_back(Site{name, {}});
    }
    editRotation(config);

    staffList(config);
    cout << "Enter staff position (0 = no visit) for each session.\n";

    // Prompt for both sessions of every day, including weekends.
    for (auto& site : config.sites) {
        for (int dayIndex = 0; dayIndex < 7; ++dayIndex) {
            for (int sessionIndex = 0; sessionIndex < 2; ++sessionIndex) {
                site.visits[dayIndex][sessionIndex] = askInt(
                    site.name + " " + days[dayIndex] + " " + sessions[sessionIndex] + ": ",
                    0, int(config.staff.size())
                );
            }
        }
    }

    return config;
}

// Display the current configuration, including unallocated sessions.
void showConfig(const Config& config) {
    cout << "\n" << config.title << " | " << formatDate(config.start)
         << " to " << formatDate(config.end) << " | rotation " << config.rotation << '\n';

    staffList(config);

    for (Date date : config.holidays) {
        cout << "Holiday: " << formatDate(date) << '\n';
    }

    for (const auto& site : config.sites) {
        cout << site.name << ":\n";
        for (int dayIndex = 0; dayIndex < 7; ++dayIndex) {
            cout << "  " << days[dayIndex]
                 << " AM " << site.visits[dayIndex][0]
                 << " PM " << site.visits[dayIndex][1] << '\n';
        }
    }
}

// Reject empty filenames, directories and symbolic links. Only permit an
// existing regular file to be overwritten after explicit confirmation.
// Noninteractive execution never overwrites an existing file.
void checkDestination(const fs::path& path, bool prompt) {
    if (path.empty()) {
        throw runtime_error("Filename required");
    }

    if (fs::exists(path) || fs::is_symlink(path)) {
        if (!fs::is_regular_file(path) || fs::is_symlink(path)) {
            throw runtime_error("Not a regular output file: " + path.string());
        }

        if (!prompt || toLowerAscii(ask("Overwrite " + path.string() + "? (y/N): ")) != "y") {
            throw runtime_error("Output already exists; not overwritten: " + path.string());
        }
    }
}

// Write a file using the supplied writer function or lambda. Binary mode
// avoids platform-specific newline translation. Check for write/close errors.
// The caller is responsible for checking the destination before writing.
template<class Writer>
void outputFile(const fs::path& path, Writer writer) {
    ofstream out(path, ios::binary);
    if (!out) {
        throw runtime_error("Cannot create " + path.string());
    }

    writer(out);
    out.close();

    if (!out) {
        throw runtime_error("Error writing " + path.string());
    }
}

// Display an advisory message without preventing generation of the rota.
void warn(const Config& config, ostream& out) {
    string warning = rotationWarning(config);
    if (!warning.empty()) {
        out << "Warning: " << warning << '\n';
    }
}
// Check both destinations before generating and writing the two reports.
void exportBoth(const Config& config, const fs::path& textPath,
                const fs::path& csvPath, bool prompt) {
    validate(config);
    // Compare normalised paths and also detect existing hard-linked files.
    if (fs::weakly_canonical(textPath) == fs::weakly_canonical(csvPath) ||
        (fs::exists(textPath) && fs::exists(csvPath) && fs::equivalent(textPath, csvPath))) {
        throw runtime_error("Text and CSV filenames must differ");
    }
    checkDestination(textPath, prompt);
    checkDestination(csvPath, prompt);
    warn(config, prompt ? cout : cerr);
    Report report = generate(config);

    outputFile(textPath, [&](ostream& out) {
        writeText(out, report);
    });
    outputFile(csvPath, [&](ostream& out) {
        writeCsv(out, report);
    });
}

// Maintain one active configuration. Validation and file errors return
// control to the menu; quitting or reaching end of input exits the program.
void interactive() {
    Config config;
    for (;;) {
        try {
            cout << "\nROTA\n"
                 << "1 New configuration\n"
                 << "2 Load configuration\n"
                 << "3 Edit period\n"
                 << "4 Edit holidays\n"
                 << "5 Edit staff\n"
                 << "6 Edit sites\n"
                 << "7 Edit rotation\n"
                 << "8 Edit visit\n"
                 << "9 Display configuration\n"
                 << "10 Save configuration\n"
                 << "11 Generate and review\n"
                 << "12 Export text and CSV\n"
                 << "Q Quit\n";

            string choice = toLowerAscii(ask("Option: "));
            if (choice == "q") {
                return;
            }
            if (choice == "1") {
                config = newConfig();
            } else if (choice == "2") {
                // Replace the active configuration only after a successful load.
                // No old allocations or generated report are carried forward.
                Config loaded = loadConfig(ask("Configuration filename: "));
                config = move(loaded);
                cout << "Loaded.\n";
            } else if (choice == "3") {
                editPeriod(config);
            } else if (choice == "4") {
                editHolidays(config);
            } else if (choice == "5") {
                config.staff = askNames("Staff");
            } else if (choice == "6") {
                editSites(config);
            } else if (choice == "7") {
                editRotation(config);
            } else if (choice == "8") {
                editVisit(config);
            } else if (choice == "9") {
                showConfig(config);
            } else if (choice == "10") {
                validate(config);
                fs::path path = ask("Configuration filename: ");
                checkDestination(path, true);
                outputFile(path, [&](ostream& out) {
                    saveConfig(out, config);
                });
                cout << "Saved.\n";
            } else if (choice == "11") {
                validate(config);
                warn(config, cout);
                writeText(cout, generate(config));
            } else if (choice == "12") {
                validate(config);
                string textPath = ask("Text report filename: ");
                string csvPath = ask("CSV filename: ");
                exportBoth(config, textPath, csvPath, true);
                cout << "Exported.\n";
            } else {
                cout << "Unknown option.\n";
            }
        } catch (const EndInput&) {
            return;
        } catch (const exception& e) {
            cout << "Error: " << e.what() << '\n';
        }
    }
}

// With no arguments, run the interactive console application.
// With --generate, produce both reports without interactive input.
// Exit status: 0 = success, 1 = processing error, 2 = invalid usage.
int main(int argc, char* argv[]) {
    try {
        if (argc == 1) {
            interactive();
            return 0;
        }

        if (argc == 5 && string(argv[1]) == "--generate") {
            auto config = loadConfig(argv[2]);
            exportBoth(config, argv[3], argv[4], false);
            return 0;
        }

        cerr << "Usage: rota [--generate configuration.tsv report.txt report.csv]\n";
        return 2;
    } catch (const exception& e) {
        cerr << "Error: " << e.what() << '\n';
        return 1;
    }
}
