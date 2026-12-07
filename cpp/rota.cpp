// ROTA V4 - modernisation of Ian Bond's 1987 advisory rota.
// C++17; standard library only. See TECHNICAL_SPECIFICATION.md.
#include <algorithm>
#include <array>
#include <charconv>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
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
const array<string,7> days = {"MON","TUE","WED","THU","FRI","SAT","SUN"};
const array<string,2> sessions = {"AM","PM"};
// Gregorian calendar: 0001-01-01 is Monday, ordinal zero.
struct Date { int y=1, m=1, d=1; };
bool operator<(Date a, Date b) { return tie(a.y,a.m,a.d)<tie(b.y,b.m,b.d); }
bool operator==(Date a, Date b) { return tie(a.y,a.m,a.d)==tie(b.y,b.m,b.d); }
bool leap(int y) { return y%4==0 && (y%100!=0 || y%400==0); }
int monthDays(int y,int m) {
    static const int lengths[]={31,28,31,30,31,30,31,31,30,31,30,31};
    return lengths[m-1]+(m==2 && leap(y));
}
bool validDate(Date d) { return d.y>=1 && d.y<=9999 && d.m>=1 && d.m<=12 && d.d>=1 && d.d<=monthDays(d.y,d.m); }
string trim(const string& s) {
    auto a=s.find_first_not_of(' '); if(a==string::npos) return "";
    return s.substr(a,s.find_last_not_of(' ')-a+1);
}
string fold(string s) { for(char& c:s) if(c>='A' && c<='Z') c=char(c-'A'+'a'); return s; }
int integer(const string& s) {
    int n=0; auto r=from_chars(s.data(),s.data()+s.size(),n);
    if(s.empty() || r.ec!=errc() || r.ptr!=s.data()+s.size()) throw runtime_error("Expected an integer: "+s);
    return n;
}
Date parseDate(const string& s) {
    if(s.size()!=10 || s[4]!='-' || s[7]!='-') throw runtime_error("Expected YYYY-MM-DD: "+s);
    for(size_t i=0;i<s.size();++i) if(i!=4 && i!=7 && (s[i]<'0'||s[i]>'9')) throw runtime_error("Invalid date: "+s);
    Date d{integer(s.substr(0,4)),integer(s.substr(5,2)),integer(s.substr(8,2))};
    if(!validDate(d)) throw runtime_error("Invalid date: "+s);
    return d;
}
string iso(Date d) { ostringstream o; o<<setfill('0')<<setw(4)<<d.y<<'-'<<setw(2)<<d.m<<'-'<<setw(2)<<d.d; return o.str(); }
int ordinal(Date d) {
    int y=d.y-1, n=365*y+y/4-y/100+y/400+d.d-1;
    for(int m=1;m<d.m;++m) n+=monthDays(d.y,m);
    return n;
}
int weekday(Date d) { return ordinal(d)%7; }
Date nextDate(Date d) { if(++d.d>monthDays(d.y,d.m)){ d.d=1; if(++d.m>12){d.m=1;++d.y;} } return d; }

// Configuration and generated report data.
struct Site { string name; array<array<int,2>,7> visits{}; };
struct Config { string title; Date start,end; set<Date> holidays; vector<string> staff; vector<Site> sites; int rotation=1; };
struct Column { size_t site; int session; string label; };
struct Row { Date date; bool holiday; vector<string> names; };
struct Report { string title; vector<Column> columns; vector<Row> rows; };
void checkName(const string& s,const string& kind) {
    if(trim(s).empty()) throw runtime_error(kind+" must not be blank");
    for(unsigned char c:s) if(c<32 || c==127) throw runtime_error(kind+" contains a control character");
}
// A staff position may occur only once per weekday and session.
void validate(const Config& c) {
    checkName(c.title,"Title");
    if(!validDate(c.start)||!validDate(c.end)||c.end<c.start) throw runtime_error("Invalid period: end must not precede start");
    for(Date d:c.holidays) if(!validDate(d)||d<c.start||c.end<d) throw runtime_error("Holiday outside period: "+iso(d));
    if(c.staff.empty()||c.sites.empty()) throw runtime_error("At least one staff member and site are required");
    set<string> names;
    for(auto& n:c.staff){checkName(n,"Staff name"); if(!names.insert(fold(trim(n))).second) throw runtime_error("Duplicate staff name: "+n);}
    names.clear();
    for(auto& s:c.sites){checkName(s.name,"Site name"); if(!names.insert(fold(trim(s.name))).second) throw runtime_error("Duplicate site name: "+s.name);}
    if(c.rotation<0 || size_t(c.rotation)>=c.staff.size()) throw runtime_error("Rotation must be between zero and staff count minus one");
    bool any=false;
    for(int d=0;d<7;++d) for(int a=0;a<2;++a) {
        set<int> occupied;
        for(auto& s:c.sites) {
            int p=s.visits[d][a];
            if(p<0 || size_t(p)>c.staff.size()) throw runtime_error("Invalid staff position at "+s.name+" "+days[d]+" "+sessions[a]);
            if(p){ any=true; if(!occupied.insert(p).second) throw runtime_error("Conflicting assignment: position "+to_string(p)+" on "+days[d]+" "+sessions[a]); }
        }
    }
    if(!any) throw runtime_error("At least one visit is required");
}
string rotationWarning(const Config& c) {
    if(c.rotation>0 && gcd(c.staff.size(),size_t(c.rotation))>1) return "Rotation does not visit every staff position in a complete cycle.";
    return "";
}
vector<string> split(const string& s) {
    vector<string> f; size_t a=0;
    for(;;){auto b=s.find('\t',a); f.push_back(s.substr(a,b==string::npos?b:b-a)); if(b==string::npos) return f; a=b+1;}
}
int indexOf(const string& s,const array<string,7>& a){auto it=find(a.begin(),a.end(),s); if(it==a.end()) throw runtime_error("Invalid weekday: "+s);return int(it-a.begin());}
int sessionOf(const string& s){if(s=="AM")return 0;if(s=="PM")return 1;throw runtime_error("Invalid session: "+s);}

// Shared TSV configuration. Parse and validate before replacing a draft.
Config loadConfig(const fs::path& path) {
    ifstream in(path); if(!in) throw runtime_error("Cannot open configuration: "+path.string());
    Config c; string line; size_t lineNo=0; set<string> seen; vector<tuple<int,int,int,int,size_t>> visits;
    while(getline(in,line)) {
        ++lineNo; if(!line.empty()&&line.back()=='\r')line.pop_back();
        if(lineNo==1){if(line.compare(0,3,"\xEF\xBB\xBF")==0)line.erase(0,3); if(line!="ROTA\t1")throw runtime_error("Invalid configuration header"); continue;}
        if(line.empty())continue;
        auto f=split(line); auto key=f[0];
        try {
            if(key=="visit"){
                if(f.size()!=5)throw runtime_error("visit requires four fields");
                int site=integer(f[1]), p=integer(f[4]); if(site<=0||p<=0)throw runtime_error("Visit indices must be positive");
                visits.emplace_back(site,indexOf(f[2],days),sessionOf(f[3]),p,lineNo);
            } else {
                if(f.size()!=2)throw runtime_error("Expected one value for "+key);
                string value=trim(f[1]);
                if(key=="title"||key=="start"||key=="end"||key=="rotation") {
                    if(!seen.insert(key).second)throw runtime_error("Repeated field: "+key);
                    if(key=="title")c.title=value; else if(key=="start")c.start=parseDate(value); else if(key=="end")c.end=parseDate(value); else c.rotation=integer(value);
                } else if(key=="staff")c.staff.push_back(value);
                else if(key=="site")c.sites.push_back(Site{value,{}});
                else if(key=="holiday")c.holidays.insert(parseDate(value));
                else throw runtime_error("Unknown record: "+key);
            }
        } catch(const exception& e){throw runtime_error("Line "+to_string(lineNo)+": "+e.what());}
    }
    if(in.bad())throw runtime_error("Error reading configuration");
    if(lineNo==0||seen.size()!=4)throw runtime_error("Missing header, title, start, end or rotation");
    for(auto [s,d,a,p,l]:visits){
        if(size_t(s)>c.sites.size())throw runtime_error("Line "+to_string(l)+": Invalid site index");
        int& slot=c.sites[size_t(s-1)].visits[d][a]; if(slot)throw runtime_error("Line "+to_string(l)+": Duplicate visit"); slot=p;
    }
    validate(c); return c;
}
void saveConfig(ostream& out,const Config& c) {
    validate(c);
    out<<"ROTA\t1\ntitle\t"<<c.title<<"\nstart\t"<<iso(c.start)<<"\nend\t"<<iso(c.end)<<"\nrotation\t"<<c.rotation<<'\n';
    for(auto& s:c.staff)out<<"staff\t"<<s<<'\n';
    for(auto& s:c.sites)out<<"site\t"<<s.name<<'\n';
    for(auto d:c.holidays)out<<"holiday\t"<<iso(d)<<'\n';
    for(size_t s=0;s<c.sites.size();++s)for(int d=0;d<7;++d)for(int a=0;a<2;++a)if(int p=c.sites[s].visits[d][a])out<<"visit\t"<<s+1<<'\t'<<days[d]<<'\t'<<sessions[a]<<'\t'<<p<<'\n';
}

// The allocation matrix is constant; only the staff offset changes.
Report generate(const Config& c) {
    validate(c); Report r{c.title,{},{}};
    for(size_t s=0;s<c.sites.size();++s)for(int a=0;a<2;++a){bool used=false;for(int d=0;d<7;++d)used|=c.sites[s].visits[d][a]!=0;if(used)r.columns.push_back({s,a,c.sites[s].name+"_"+sessions[a]});}
    size_t offset=0;
    for(Date d=c.start;;d=nextDate(d)){
        int w=weekday(d); if(w==0 && !(d==c.start))offset=(offset+size_t(c.rotation))%c.staff.size();
        bool holiday=c.holidays.count(d)!=0, visit=false; Row row{d,holiday,{}};
        for(auto& col:r.columns){int p=c.sites[col.site].visits[w][col.session]; visit|=p!=0;row.names.push_back(p&&!holiday?c.staff[(offset+size_t(p-1))%c.staff.size()]:"");}
        if(w<5||visit||holiday)r.rows.push_back(move(row));
        if(d==c.end)break;
    }
    return r;
}

// Both report formats consume the same resolved assignment rows.
string csv(string s){if(s.find_first_of(",\"\r\n")==string::npos)return s;string r="\"";for(char c:s){if(c=='\"')r+='\"';r+=c;}return r+'\"';}
void writeCsv(ostream& out,const Report& r){out<<"date";for(auto& c:r.columns)out<<','<<csv(c.label);out<<",status\n";for(auto& row:r.rows){out<<iso(row.date);for(auto& n:row.names)out<<','<<csv(n);out<<','<<(row.holiday?"BANK HOLIDAY":"")<<'\n';}}
size_t width(const string& s){size_t n=0;for(unsigned char c:s)if((c&0xC0)!=0x80)++n;return n;}
string pad(const string& s,size_t w){return s+string(w-width(s),' ');}
void writeText(ostream& out,const Report& r){
    vector<size_t> widths; for(auto& c:r.columns)widths.push_back(width(c.label));
    for(auto& row:r.rows)for(size_t j=0;j<widths.size();++j)widths[j]=max(widths[j],width(row.names[j]));
    size_t length=17+12;for(auto w:widths)length+=w+2;
    out<<r.title<<"\n\n"<<"Date        Day  ";for(size_t j=0;j<widths.size();++j)out<<pad(r.columns[j].label,widths[j])<<"  ";out<<"Status\n"<<string(length,'-')<<'\n';
    int lastWeek=-1;
    for(auto& row:r.rows){int week=ordinal(row.date)/7;if(lastWeek!=-1&&week!=lastWeek)out<<string(length,'-')<<'\n';lastWeek=week;out<<iso(row.date)<<"  "<<days[weekday(row.date)]<<"  ";for(size_t j=0;j<widths.size();++j)out<<pad(row.names[j],widths[j])<<"  ";out<<(row.holiday?"BANK HOLIDAY":"")<<'\n';}
}

// Console user interface and file handling.
struct EndInput {};
string ask(const string& prompt){cout<<prompt;string s;if(!getline(cin,s))throw EndInput{};return trim(s);}
int askInt(const string& prompt,int low,int high){for(;;){try{int v=integer(ask(prompt));if(v<low||v>high)throw runtime_error("Value outside permitted range");return v;}catch(const exception& e){cout<<"Error: "<<e.what()<<'\n';}}}
Date askDate(const string& prompt){for(;;){try{return parseDate(ask(prompt));}catch(const exception& e){cout<<"Error: "<<e.what()<<'\n';}}}
string askName(const string& prompt){for(;;){try{auto s=ask(prompt);checkName(s,"Name/title");return s;}catch(const exception& e){cout<<"Error: "<<e.what()<<'\n';}}}
void editPeriod(Config& c){auto t=askName("Title: ");auto a=askDate("Start (YYYY-MM-DD): ");auto b=askDate("End (YYYY-MM-DD): ");if(b<a)throw runtime_error("End precedes start");c.title=t;c.start=a;c.end=b;}
void editHolidays(Config& c){set<Date> h;cout<<"Enter holiday dates; blank to finish.\n";for(;;){auto s=ask("Holiday: ");if(s.empty())break;auto d=parseDate(s);if(d<c.start||c.end<d)throw runtime_error("Holiday outside period");h.insert(d);}c.holidays=move(h);}
vector<string> askNames(const string& kind){vector<string> n;set<string> seen;cout<<"Enter "<<kind<<" names in order; blank to finish.\n";for(;;){auto s=ask(kind+": ");if(s.empty())break;checkName(s,kind);if(!seen.insert(fold(s)).second)throw runtime_error("Duplicate name: "+s);n.push_back(s);}if(n.empty())throw runtime_error("At least one "+kind+" required");return n;}
void editSites(Config& c){auto names=askNames("Site");vector<Site> sites;for(auto& name:names){auto it=find_if(c.sites.begin(),c.sites.end(),[&](auto& s){return s.name==name;});sites.push_back(it==c.sites.end()?Site{name,{}}:*it);}c.sites=move(sites);}
void editRotation(Config& c){if(c.staff.empty())throw runtime_error("Enter staff first");auto s=ask("Weekly left rotation [default "+to_string(c.staff.size()>1?1:0)+"]: ");int p=s.empty()?int(c.staff.size()>1):integer(s);if(p<0||size_t(p)>=c.staff.size())throw runtime_error("Invalid rotation step");c.rotation=p;}
void staffList(const Config& c){for(size_t i=0;i<c.staff.size();++i)cout<<i+1<<". "<<c.staff[i]<<'\n';}
void editVisit(Config& c){if(c.sites.empty()||c.staff.empty())throw runtime_error("Enter sites and staff first");for(size_t i=0;i<c.sites.size();++i)cout<<i+1<<". "<<c.sites[i].name<<'\n';int s=askInt("Site number: ",1,int(c.sites.size()));int d=indexOf(ask("Day (MON-SUN): "),days),a=sessionOf(ask("Session (AM/PM): "));staffList(c);int p=askInt("Staff position (0 = none): ",0,int(c.staff.size()));c.sites[size_t(s-1)].visits[d][a]=p;}
Config newConfig(){Config c;editPeriod(c);editHolidays(c);c.staff=askNames("Staff");editSites(c);editRotation(c);staffList(c);cout<<"Enter staff position (0 = no visit) for each session.\n";for(auto& s:c.sites)for(int d=0;d<7;++d)for(int a=0;a<2;++a)s.visits[d][a]=askInt(s.name+" "+days[d]+" "+sessions[a]+": ",0,int(c.staff.size()));return c;}
void showConfig(const Config& c){cout<<"\n"<<c.title<<" | "<<iso(c.start)<<" to "<<iso(c.end)<<" | rotation "<<c.rotation<<'\n';staffList(c);for(auto d:c.holidays)cout<<"Holiday: "<<iso(d)<<'\n';for(auto& s:c.sites){cout<<s.name<<":\n";for(int d=0;d<7;++d)cout<<"  "<<days[d]<<" AM "<<s.visits[d][0]<<" PM "<<s.visits[d][1]<<'\n';}}
void checkDestination(const fs::path& p,bool prompt){if(p.empty())throw runtime_error("Filename required");if(fs::exists(p)||fs::is_symlink(p)){if(!fs::is_regular_file(p)||fs::is_symlink(p))throw runtime_error("Not a regular output file: "+p.string());if(!prompt||fold(ask("Overwrite "+p.string()+"? (y/N): "))!="y")throw runtime_error("Output already exists; not overwritten: "+p.string());}}
template<class Writer>void outputFile(const fs::path& p,Writer writer){ofstream out(p,ios::binary);if(!out)throw runtime_error("Cannot create "+p.string());writer(out);out.close();if(!out)throw runtime_error("Error writing "+p.string());}
void warn(const Config& c,ostream& out){auto s=rotationWarning(c);if(!s.empty())out<<"Warning: "<<s<<'\n';}
void exportBoth(const Config& c,const fs::path& text,const fs::path& csvPath,bool prompt){
    validate(c);if(fs::weakly_canonical(text)==fs::weakly_canonical(csvPath)||(fs::exists(text)&&fs::exists(csvPath)&&fs::equivalent(text,csvPath)))throw runtime_error("Text and CSV filenames must differ");
    checkDestination(text,prompt);checkDestination(csvPath,prompt);warn(c,prompt?cout:cerr);auto r=generate(c);
    outputFile(text,[&](ostream& o){writeText(o,r);});outputFile(csvPath,[&](ostream& o){writeCsv(o,r);});
}
void interactive(){Config c;for(;;){try{
    cout<<"\nROTA V4\n1 New configuration\n2 Load configuration\n3 Edit period\n4 Edit holidays\n5 Edit staff\n6 Edit sites\n7 Edit rotation\n8 Edit visit\n9 Display configuration\n10 Save configuration\n11 Generate and review\n12 Export text and CSV\nQ Quit\n";
    auto choice=fold(ask("Option: "));if(choice=="q")return;
    if(choice=="1")c=newConfig();else if(choice=="2"){auto temp=loadConfig(ask("Configuration filename: "));c=move(temp);cout<<"Loaded.\n";}
    else if(choice=="3")editPeriod(c);else if(choice=="4")editHolidays(c);else if(choice=="5")c.staff=askNames("Staff");else if(choice=="6")editSites(c);else if(choice=="7")editRotation(c);else if(choice=="8")editVisit(c);else if(choice=="9")showConfig(c);
    else if(choice=="10"){validate(c);fs::path p=ask("Configuration filename: ");checkDestination(p,true);outputFile(p,[&](ostream& o){saveConfig(o,c);});cout<<"Saved.\n";}
    else if(choice=="11"){validate(c);warn(c,cout);writeText(cout,generate(c));}
    else if(choice=="12"){validate(c);auto t=ask("Text report filename: ");auto v=ask("CSV filename: ");exportBoth(c,t,v,true);cout<<"Exported.\n";}
    else cout<<"Unknown option.\n";
}catch(const EndInput&){return;}catch(const exception& e){cout<<"Error: "<<e.what()<<'\n';}}}
int main(int argc,char* argv[]){try{if(argc==1){interactive();return 0;}if(argc==5&&string(argv[1])=="--generate"){auto c=loadConfig(argv[2]);exportBoth(c,argv[3],argv[4],false);return 0;}cerr<<"Usage: rota [--generate configuration.tsv report.txt report.csv]\n";return 2;}catch(const exception& e){cerr<<"Error: "<<e.what()<<'\n';return 1;}}
