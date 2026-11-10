// SportsFacilityBooking.cpp
// Sports Facility Booking System - terminal UI only (Workshop 1, BAXU 2913)
// Contains: console helpers, demo data, and the member functions of class SportsFacilityBooking.

#define _CRT_SECURE_NO_WARNINGS   // lets Visual Studio accept localtime()

#include "SportsFacilityBooking.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <set>
#include <sstream>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#else
#include <unistd.h>
#endif

// ================================================================ 1. Console helpers
namespace ui {


// ---- console control and layout ----
void initConsole();                                   // enable colours when the terminal supports them
void clearScreen();
void waitEnter();                                         // "Press Enter to continue..."
void line(char c = '-', int n = 72);
void banner(const std::string& breadcrumb);           // title bar + signed-in user + breadcrumb
void title(const std::string& text);                  // screen title
void success(const std::string& msg);
void error(const std::string& msg);
void info(const std::string& msg);
std::string bold(const std::string& s);

// ---- input with validation ----
std::string readLine(const std::string& prompt, bool required = true);
std::string readLineDefault(const std::string& prompt, const std::string& current);  // Enter keeps current
int         readInt(const std::string& prompt, int minV, int maxV);
double      readDouble(const std::string& prompt, double minV, bool exclusive = false);
std::string readEmail(const std::string& prompt, const std::string& current = "");
std::string readPhone(const std::string& prompt, const std::string& current = "");
std::string readDate(const std::string& prompt, bool allowPast, bool required);     // DD/MM/YYYY
std::string readTime(const std::string& prompt);                                    // HH:MM
bool        confirm(const std::string& prompt);                                     // y / n

// ---- menus and tables ----
int  menu(const std::string& heading, const std::vector<std::string>& options,
          const std::string& zeroLabel = "Back");     // returns 1..n, or 0 for the zero option
void printTable(const std::vector<std::string>& headers,
                const std::vector<std::vector<std::string> >& rows,
                const std::vector<int>& widths);

// ---- small helpers ----
std::string lower(std::string s);
bool        containsText(const std::string& hay, const std::string& needle);  // case-insensitive
std::string fmt2(double v);                           // 12.5 -> "12.50"
std::string today();                                  // DD/MM/YYYY
int         dateKey(const std::string& s);            // YYYYMMDD, or -1 if invalid
int         timeMinutes(const std::string& s);        // minutes since midnight, or -1
}  // namespace ui

Session g_session;   // the user who is signed in

// Utils.cpp - implementation of the console helpers



namespace ui {

namespace {

bool g_color = false;
const char* RESET  = "\033[0m";
const char* BOLD   = "\033[1m";
const char* RED    = "\033[31m";
const char* GREEN  = "\033[32m";
const char* CYAN   = "\033[36m";

std::string paint(const std::string& s, const char* code) {
    (void)code;
    return s;
}

std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

bool toNumber(const std::string& t, int& out) {
    if (t.empty() || t.size() > 4) return false;
    for (size_t i = 0; i < t.size(); ++i)
        if (!std::isdigit(static_cast<unsigned char>(t[i]))) return false;
    out = std::atoi(t.c_str());
    return true;
}

bool parseDMY(const std::string& s, int& d, int& m, int& y) {
    size_t p1 = s.find('/');
    if (p1 == std::string::npos) return false;
    size_t p2 = s.find('/', p1 + 1);
    if (p2 == std::string::npos) return false;
    if (!toNumber(s.substr(0, p1), d)) return false;
    if (!toNumber(s.substr(p1 + 1, p2 - p1 - 1), m)) return false;
    if (!toNumber(s.substr(p2 + 1), y)) return false;
    if (y < 2000 || y > 2100 || m < 1 || m > 12 || d < 1) return false;
    static const int dim[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int maxDay = dim[m - 1];
    if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) maxDay = 29;
    return d <= maxDay;
}

}  // namespace

// ---------------------------------------------------------------- console
void initConsole() {
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (h != INVALID_HANDLE_VALUE && GetConsoleMode(h, &mode))
        g_color = SetConsoleMode(h, mode | 0x0004) != 0;   // ENABLE_VIRTUAL_TERMINAL_PROCESSING
#else
    g_color = isatty(fileno(stdout)) != 0;
#endif
}

void clearScreen() {
    if (g_color) {
        std::cout << "\033[2J\033[H";
    } else {
#ifdef _WIN32
        std::system("cls");
#else
        std::cout << "\n";
#endif
    }
}

void waitEnter() {
    std::cout << "\n  Press Enter to continue...";
    std::string s;
    if (!std::getline(std::cin, s)) { std::cout << "\n"; std::exit(0); }
}

void line(char c, int n) { std::cout << std::string(n, c) << "\n"; }

void banner(const std::string& breadcrumb) {
    line('=');
    std::string left = "  SPORTS FACILITY BOOKING SYSTEM";
    std::string right = g_session.signedIn ? g_session.name + " (" + g_session.userType + ")  " : "";
    int gap = 72 - static_cast<int>(left.size() + right.size());
    if (gap < 1) gap = 1;
    std::cout << paint(left, BOLD) << std::string(gap, ' ') << right << "\n";
    line('=');
    std::cout << "  " << paint(breadcrumb, CYAN) << "\n";
}

void title(const std::string& text) {
    std::cout << "\n  " << paint("=== " + text + " ===", BOLD) << "\n\n";
}

void success(const std::string& msg) { std::cout << "\n  " << paint("[OK] " + msg, GREEN) << "\n"; }
void error(const std::string& msg)   { std::cout << "\n  " << paint("[!] " + msg, RED) << "\n"; }
void info(const std::string& msg)    { std::cout << "  " << paint(msg, CYAN) << "\n"; }
std::string bold(const std::string& s) { return paint(s, BOLD); }

// ---------------------------------------------------------------- input
std::string readLine(const std::string& prompt, bool required) {
    while (true) {
        std::cout << prompt;
        std::string s;
        if (!std::getline(std::cin, s)) { std::cout << "\n"; std::exit(0); }
        s = trim(s);
        if (!s.empty() || !required) return s;
        error("This field is required.");
    }
}

std::string readLineDefault(const std::string& prompt, const std::string& current) {
    std::string s = readLine(prompt + " [" + current + "] : ", false);
    return s.empty() ? current : s;
}

int readInt(const std::string& prompt, int minV, int maxV) {
    while (true) {
        std::string s = readLine(prompt, true);
        bool ok = s.size() < 9;
        for (size_t i = 0; i < s.size(); ++i)
            if (!std::isdigit(static_cast<unsigned char>(s[i]))) ok = false;
        if (ok) {
            int v = std::atoi(s.c_str());
            if (v >= minV && v <= maxV) return v;
        }
        error("Please enter a number from " + std::to_string(minV) + " to " + std::to_string(maxV) + ".");
    }
}

double readDouble(const std::string& prompt, double minV, bool exclusive) {
    while (true) {
        std::string s = readLine(prompt, true);
        char* end = 0;
        double v = std::strtod(s.c_str(), &end);
        if (*end == '\0' && (exclusive ? v > minV : v >= minV)) return v;
        error(std::string("Please enter a number ") + (exclusive ? "greater than " : "of ") + fmt2(minV) + (exclusive ? "." : " or more."));
    }
}

std::string readEmail(const std::string& prompt, const std::string& current) {
    while (true) {
        std::string s = readLine(prompt, current.empty());
        if (s.empty()) return current;
        size_t at = s.find('@');
        size_t dot = s.find('.', at == std::string::npos ? 0 : at);
        if (at != std::string::npos && at > 0 && dot != std::string::npos && dot > at + 1 && dot + 1 < s.size() &&
            s.find(' ') == std::string::npos)
            return s;
        error("Invalid email format (example: name@utem.edu.my).");
    }
}

std::string readPhone(const std::string& prompt, const std::string& current) {
    while (true) {
        std::string s = readLine(prompt, current.empty());
        if (s.empty()) return current;
        bool ok = s.size() >= 9 && s.size() <= 12;
        for (size_t i = 0; i < s.size(); ++i)
            if (!std::isdigit(static_cast<unsigned char>(s[i]))) ok = false;
        if (ok) return s;
        error("Phone number must be 9 to 12 digits.");
    }
}

std::string readDate(const std::string& prompt, bool allowPast, bool required) {
    while (true) {
        std::string s = readLine(prompt, required);
        if (s.empty()) return "";
        int d, m, y;
        if (!parseDMY(s, d, m, y)) { error("Invalid date. Use DD/MM/YYYY."); continue; }
        char buf[16];
        std::snprintf(buf, sizeof(buf), "%02d/%02d/%04d", d, m, y);
        if (!allowPast && dateKey(buf) < dateKey(today())) { error("Past date not allowed."); continue; }
        return buf;
    }
}

std::string readTime(const std::string& prompt) {
    while (true) {
        std::string s = readLine(prompt, true);
        int mins = timeMinutes(s);
        if (mins >= 0) {
            char buf[16];
            std::snprintf(buf, sizeof(buf), "%02d:%02d", mins / 60, mins % 60);
            return buf;
        }
        error("Invalid time. Use HH:MM (24-hour).");
    }
}

bool confirm(const std::string& prompt) {
    while (true) {
        std::string s = lower(readLine("  " + prompt + " (y/n): ", true));
        if (s == "y" || s == "yes") return true;
        if (s == "n" || s == "no") return false;
        error("Please answer y or n.");
    }
}

// ---------------------------------------------------------------- menus / tables
int menu(const std::string& heading, const std::vector<std::string>& options, const std::string& zeroLabel) {
    std::cout << "\n  " << paint(heading, BOLD) << "\n  " << std::string(60, '-') << "\n";
    for (size_t i = 0; i < options.size(); ++i)
        std::cout << "   [" << i + 1 << "] " << options[i] << "\n";
    std::cout << "   [0] " << zeroLabel << "\n\n";
    return readInt("  Select option: ", 0, static_cast<int>(options.size()));
}

void printTable(const std::vector<std::string>& headers,
                const std::vector<std::vector<std::string> >& rows,
                const std::vector<int>& widths) {
    std::string sep = "  +";
    for (size_t i = 0; i < widths.size(); ++i) sep += std::string(widths[i] + 2, '-') + "+";

    std::ostringstream hdr;
    hdr << "  |";
    for (size_t i = 0; i < headers.size(); ++i) {
        std::string c = headers[i];
        if (static_cast<int>(c.size()) > widths[i]) c = c.substr(0, widths[i]);
        hdr << " " << c << std::string(widths[i] - c.size(), ' ') << " |";
    }
    std::cout << sep << "\n" << paint(hdr.str(), BOLD) << "\n" << sep << "\n";

    for (size_t r = 0; r < rows.size(); ++r) {
        std::cout << "  |";
        for (size_t i = 0; i < widths.size(); ++i) {
            std::string c = i < rows[r].size() ? rows[r][i] : "";
            if (static_cast<int>(c.size()) > widths[i]) c = c.substr(0, widths[i] - 1) + ".";
            std::cout << " " << c << std::string(widths[i] - c.size(), ' ') << " |";
        }
        std::cout << "\n";
    }
    std::cout << sep << "\n";
}

// ---------------------------------------------------------------- helpers
std::string lower(std::string s) {
    for (size_t i = 0; i < s.size(); ++i) s[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(s[i])));
    return s;
}

bool containsText(const std::string& hay, const std::string& needle) {
    return lower(hay).find(lower(needle)) != std::string::npos;
}

std::string fmt2(double v) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%.2f", v);
    return buf;
}

std::string today() {
    std::time_t t = std::time(0);
    char buf[16];
    std::strftime(buf, sizeof(buf), "%d/%m/%Y", std::localtime(&t));
    return buf;
}

int dateKey(const std::string& s) {
    int d, m, y;
    if (!parseDMY(s, d, m, y)) return -1;
    return y * 10000 + m * 100 + d;
}

int timeMinutes(const std::string& s) {
    size_t p = s.find(':');
    if (p == std::string::npos || p == 0 || p + 1 >= s.size()) return -1;
    int h, m;
    if (!toNumber(s.substr(0, p), h) || !toNumber(s.substr(p + 1), m)) return -1;
    if (h < 0 || h > 23 || m < 0 || m > 59) return -1;
    return h * 60 + m;
}

}  // namespace ui

// ================================================================ 2. Demo data (no database)
// SampleData.cpp

const std::vector<UserRec>& sampleUsers() {
    static std::vector<UserRec> v;
    if (v.empty()) {
        UserRec a[] = {
            {1, "Ahmad Faiz",    "faiz@utem.edu.my",    "0123456781", "Student", "B152510001", "Active"},
            {2, "Aisyah Rahman", "aisyah@utem.edu.my",  "0123456782", "Student", "B152510042", "Active"},
            {3, "Daniel Lim",    "daniel@utem.edu.my",  "0123456783", "Staff",   "S0034",      "Active"},
            {4, "Nur Hana",      "hana@utem.edu.my",    "0123456784", "Admin",   "S0001",      "Active"},
            {5, "Wong Mei Ling", "meiling@utem.edu.my", "0123456785", "Student", "B152410088", "Inactive"}};
        v.assign(a, a + 5);
    }
    return v;
}

const std::vector<FacilityTypeRec>& sampleTypes() {
    static std::vector<FacilityTypeRec> v;
    if (v.empty()) {
        FacilityTypeRec a[] = {{1, "Badminton"}, {2, "Futsal"}, {3, "Squash"}, {4, "Gym"}};
        v.assign(a, a + 4);
    }
    return v;
}

const std::vector<FacilityRec>& sampleFacilities() {
    static std::vector<FacilityRec> v;
    if (v.empty()) {
        FacilityRec a[] = {
            {1, 1, "Badminton Court 1", "Sports Hall A", 4,  10.00, "Available"},
            {2, 1, "Badminton Court 2", "Sports Hall A", 4,  10.00, "Available"},
            {3, 2, "Futsal Field",      "Outdoor",       14, 40.00, "Maintenance"},
            {4, 3, "Squash Court 1",    "Sports Hall B", 2,  15.00, "Available"},
            {5, 4, "Gym",               "Sports Hall C", 30, 5.00,  "Closed"}};
        v.assign(a, a + 5);
    }
    return v;
}

const std::vector<SlotRec>& sampleSlots() {
    static std::vector<SlotRec> v;
    if (v.empty()) {
        SlotRec a[] = {{1, "08:00", "09:00"}, {2, "09:00", "10:00"}, {3, "10:00", "11:00"}, {4, "11:00", "12:00"},
                       {5, "14:00", "15:00"}, {6, "15:00", "16:00"}, {7, "16:00", "17:00"}, {8, "17:00", "18:00"}};
        v.assign(a, a + 8);
    }
    return v;
}

const std::vector<BookingRec>& sampleBookings() {
    static std::vector<BookingRec> v;
    if (v.empty()) {
        BookingRec b;
        b.id = 1024; b.facilityId = 1; b.date = "02/11/2026"; b.slots = {1, 2};
        b.ownerId = "B152510001"; b.total = 20.00; b.status = "Confirmed"; b.hasDamage = false; v.push_back(b);
        b.id = 1030; b.facilityId = 1; b.date = "02/11/2026"; b.slots = {4};
        b.ownerId = "B152510042"; b.total = 10.00; b.status = "Confirmed"; b.hasDamage = false; v.push_back(b);
        b.id = 1019; b.facilityId = 4; b.date = "28/10/2026"; b.slots = {7};
        b.ownerId = "B152510001"; b.total = 15.00; b.status = "Confirmed"; b.hasDamage = false; v.push_back(b);
        b.id = 1012; b.facilityId = 1; b.date = "18/10/2026"; b.slots = {3};
        b.ownerId = "B152510042"; b.total = 10.00; b.status = "Confirmed"; b.hasDamage = true; v.push_back(b);
        b.id = 1007; b.facilityId = 2; b.date = "20/10/2026"; b.slots = {2};
        b.ownerId = "S0034"; b.total = 10.00; b.status = "Confirmed"; b.hasDamage = false; v.push_back(b);
        b.id = 998; b.facilityId = 3; b.date = "15/10/2026"; b.slots = {8};
        b.ownerId = "B152510042"; b.total = 40.00; b.status = "Cancelled"; b.hasDamage = false; v.push_back(b);
    }
    return v;
}

const UserRec* findUser(int id) {
    const std::vector<UserRec>& v = sampleUsers();
    for (size_t i = 0; i < v.size(); ++i) if (v[i].id == id) return &v[i];
    return 0;
}

const UserRec* findUserByIdNo(const std::string& idNo) {
    const std::vector<UserRec>& v = sampleUsers();
    for (size_t i = 0; i < v.size(); ++i) {
        const std::string& a = v[i].idNo;
        if (a.size() != idNo.size()) continue;
        bool same = true;
        for (size_t k = 0; k < a.size(); ++k)
            if ((a[k] | 32) != (idNo[k] | 32)) same = false;   // case-insensitive for letters and digits
        if (same) return &v[i];
    }
    return 0;
}

const FacilityRec* findFacility(int id) {
    const std::vector<FacilityRec>& v = sampleFacilities();
    for (size_t i = 0; i < v.size(); ++i) if (v[i].id == id) return &v[i];
    return 0;
}

const BookingRec* findBooking(int id) {
    const std::vector<BookingRec>& v = sampleBookings();
    for (size_t i = 0; i < v.size(); ++i) if (v[i].id == id) return &v[i];
    return 0;
}

const SlotRec* findSlot(int id) {
    const std::vector<SlotRec>& v = sampleSlots();
    for (size_t i = 0; i < v.size(); ++i) if (v[i].id == id) return &v[i];
    return 0;
}

std::string typeName(int typeId) {
    const std::vector<FacilityTypeRec>& v = sampleTypes();
    for (size_t i = 0; i < v.size(); ++i) if (v[i].id == typeId) return v[i].name;
    return "?";
}

std::string slotLabel(int slotId) {
    const SlotRec* s = findSlot(slotId);
    return s ? s->start + "-" + s->end : "?";
}

std::string slotsText(const BookingRec& b) {
    // Join neighbouring slots: 08:00-09:00 + 09:00-10:00 -> 08:00-10:00
    std::string out;
    std::string curStart, curEnd;
    for (size_t i = 0; i < b.slots.size(); ++i) {
        const SlotRec* s = findSlot(b.slots[i]);
        if (!s) continue;
        if (!curStart.empty() && curEnd == s->start) {
            curEnd = s->end;
        } else {
            if (!curStart.empty()) out += (out.empty() ? "" : ",") + curStart + "-" + curEnd;
            curStart = s->start; curEnd = s->end;
        }
    }
    if (!curStart.empty()) out += (out.empty() ? "" : ",") + curStart + "-" + curEnd;
    return out;
}

bool isSlotBooked(int facilityId, const std::string& date, int slotId, int exceptBookingId = 0) {
    const std::vector<BookingRec>& v = sampleBookings();
    for (size_t i = 0; i < v.size(); ++i) {
        const BookingRec& b = v[i];
        if (b.id == exceptBookingId || b.status == "Cancelled") continue;
        if (b.facilityId != facilityId || b.date != date) continue;
        for (size_t k = 0; k < b.slots.size(); ++k)
            if (b.slots[k] == slotId) return true;
    }
    return false;
}

bool userHasBookings(const std::string& idNo) {
    const std::vector<BookingRec>& v = sampleBookings();
    for (size_t i = 0; i < v.size(); ++i) if (v[i].ownerId == idNo) return true;
    return false;
}

bool facilityHasBookings(int facilityId) {
    const std::vector<BookingRec>& v = sampleBookings();
    for (size_t i = 0; i < v.size(); ++i) if (v[i].facilityId == facilityId) return true;
    return false;
}

// ================================================================ 3. Admin-only check
// Session.cpp


bool requireAdmin(const std::string& breadcrumb) {
    if (g_session.isAdmin()) return true;
    ui::clearScreen();
    ui::banner(breadcrumb);
    ui::error("Access denied. This function is for Administrators only.");
    ui::waitEnter();
    return false;
}

using namespace ui;

// ================================================================ 4. Screens (member functions)

void SportsFacilityBooking::run() {
    initConsole();

    // Sign in, use the system, log out, and go back to the sign-in screen.
    while (signIn()) {
        homeScreen();
    }

    clearScreen();
    std::cout << "\n  Thank you for using the Sports Facility Booking System.\n\n";
}

// AuthUI.cpp



// Function 1.6 Sign In
bool SportsFacilityBooking::signIn() {
    while (true) {
        clearScreen();
        banner("Sign In");
        title("Sign In");
        info("Demo IDs (UI only):  S0001 = Admin   S0034 = Staff   B152510001 = Student");
        info("Enter 0 to exit the program.");
        std::cout << "\n";

        std::string id = readLine("  Matric / Staff ID number : ");
        if (id == "0") return false;

        const UserRec* u = findUserByIdNo(id);
        if (!u)                      { error("ID number not registered."); waitEnter(); continue; }
        if (u->status != "Active")   { error("Account is inactive.");      waitEnter(); continue; }

        g_session.signedIn = true;
        g_session.name     = u->name;
        g_session.userType = u->type;
        g_session.idNumber = u->idNo;
        return true;
    }
}

// Function 1.7 Log Out
bool SportsFacilityBooking::logOut() {
    clearScreen();
    banner("Home > Log Out");
    title("Log Out");
    if (!confirm("Do you want to log out?")) return false;
    g_session.clear();
    success("Logged out successfully.");
    waitEnter();
    return true;
}

// Main Home Screen: the menu shows only what the user type may open
void SportsFacilityBooking::homeScreen() {
    while (true) {
        clearScreen();
        banner("Home");
        title("Main Home Screen");
        std::cout << "  Welcome, " << g_session.name << ".\n";

        std::vector<std::string> options;
        std::vector<int> action;                      // 1 users, 2 facilities, 3 bookings, 4 reports
        if (g_session.isAdmin()) { options.push_back("User Management");     action.push_back(1); }
        options.push_back("Facility Management");                            action.push_back(2);
        options.push_back("Booking Management");                             action.push_back(3);
        if (g_session.isAdmin()) { options.push_back("Reporting");           action.push_back(4); }

        int choice = menu("Select a module", options, "Log Out");
        if (choice == 0) {
            if (logOut()) return;
            continue;
        }
        switch (action[choice - 1]) {
            case 1: runUserManagement();     break;
            case 2: runFacilityManagement(); break;
            case 3: runBookingManagement();  break;
            case 4: runReporting();          break;
        }
    }
}

// UserUI.cpp - screens for the User Management module




const std::string USER_CRUMB = "Home > User Management";

std::vector<std::string> userTypes() {
    std::vector<std::string> v;
    v.push_back("Student"); v.push_back("Staff"); v.push_back("Admin");
    return v;
}

std::vector<std::string> userStatuses() {
    std::vector<std::string> v;
    v.push_back("Active"); v.push_back("Inactive");
    return v;
}

void demoNote() { info("UI demo only - nothing is saved to a database."); }

void showUserTable(const std::vector<UserRec>& list) {
    std::vector<std::vector<std::string> > rows;
    for (size_t i = 0; i < list.size(); ++i) {
        std::vector<std::string> r;
        r.push_back(std::to_string(list[i].id));
        r.push_back(list[i].name);
        r.push_back(list[i].email);
        r.push_back(list[i].type);
        r.push_back(list[i].idNo);
        r.push_back(list[i].status);
        rows.push_back(r);
    }
    std::vector<int> w;
    w.push_back(3); w.push_back(15); w.push_back(20); w.push_back(7); w.push_back(11); w.push_back(8);
    std::vector<std::string> h;
    h.push_back("ID"); h.push_back("Full name"); h.push_back("Email"); h.push_back("Type");
    h.push_back("ID number"); h.push_back("Status");
    printTable(h, rows, w);
}

bool emailTaken(const std::string& email, int exceptId) {
    const std::vector<UserRec>& v = sampleUsers();
    for (size_t i = 0; i < v.size(); ++i)
        if (v[i].id != exceptId && lower(v[i].email) == lower(email)) return true;
    return false;
}

bool byName(const UserRec& a, const UserRec& b) { return lower(a.name) < lower(b.name); }

// ---- 1.1 Add User ----
void SportsFacilityBooking::addUser() {
    clearScreen();
    banner(USER_CRUMB + " > Add User");
    title("Add User");
    info("Fields marked * are required.\n");

    std::string name = readLine("  Full name *                : ");
    std::string email = readEmail("  Email *                    : ");
    while (emailTaken(email, 0)) {
        error("Email already registered.");
        email = readEmail("  Email *                    : ");
    }
    std::string phone = readPhone("  Phone no. *                : ");
    int t = menu("User type *", userTypes(), "Cancel");
    if (t == 0) return;
    std::string idNo = readLine("  Matric / Staff ID number * : ");
    std::cout << "  Status                     : Active (default)\n";

    std::cout << "\n";
    line('-');
    std::cout << "  Name  : " << name << "\n  Email : " << email << "\n  Phone : " << phone
              << "\n  Type  : " << userTypes()[t - 1] << "\n  ID no.: " << idNo << "\n";
    line('-');
    if (confirm("Save this user?")) { success("User added successfully."); demoNote(); }
    else info("Cancelled.");
    waitEnter();
}

// ---- 1.2 View User ----
void SportsFacilityBooking::viewUsers() {
    clearScreen();
    banner(USER_CRUMB + " > View User");
    title("User List");
    std::vector<UserRec> list = sampleUsers();
    if (list.empty()) { error("No users found."); waitEnter(); return; }
    showUserTable(list);
    std::cout << "  " << list.size() << " record(s).\n";
    waitEnter();
}

// ---- 1.3 Update User ----
void SportsFacilityBooking::updateUser() {
    clearScreen();
    banner(USER_CRUMB + " > Update User");
    title("Update User");
    int id = readInt("  Enter UserID to update (0 to cancel): ", 0, 99999);
    if (id == 0) return;
    const UserRec* u = findUser(id);
    if (!u) { error("User not found."); waitEnter(); return; }

    info("Press Enter to keep the current value.\n");
    std::string name  = readLineDefault("  Full name", u->name);
    std::string email = readEmail("  Email [" + u->email + "] : ", u->email);
    while (emailTaken(email, u->id)) {
        error("Email already in use.");
        email = readEmail("  Email [" + u->email + "] : ", u->email);
    }
    std::string phone = readPhone("  Phone no. [" + u->phone + "] : ", u->phone);
    int t = menu("User type (current: " + u->type + ")", userTypes(), "Keep current");
    int s = menu("Status (current: " + u->status + ")", userStatuses(), "Keep current");

    std::cout << "\n";
    if (confirm("Save changes?")) { success("User updated successfully."); demoNote(); }
    else info("Cancelled.");
    (void)name; (void)email; (void)phone; (void)t; (void)s;
    waitEnter();
}

// ---- 1.4 Delete User ----
void SportsFacilityBooking::deleteUser() {
    clearScreen();
    banner(USER_CRUMB + " > Delete User");
    title("Delete User");
    int id = readInt("  Enter UserID to delete (0 to cancel): ", 0, 99999);
    if (id == 0) return;
    const UserRec* u = findUser(id);
    if (!u) { error("User not found."); waitEnter(); return; }

    std::vector<UserRec> one(1, *u);
    showUserTable(one);

    if (userHasBookings(u->idNo)) {
        info("This user has booking records, so the record is kept for history.");
        if (confirm("Set Status = 'Inactive' instead of deleting?")) { success("User deactivated."); demoNote(); }
        else info("Cancelled.");
    } else {
        if (confirm("Confirm deletion?")) { success("User deleted successfully."); demoNote(); }
        else info("Cancelled.");
    }
    waitEnter();
}

// ---- 1.5 Search User (multi-criteria, partial match) ----
void SportsFacilityBooking::searchUsers() {
    bool again = true;
    while (again) {
        clearScreen();
        banner(USER_CRUMB + " > Search User");
        title("Search User");
        info("Fill in any criteria. Press Enter to skip a criterion.\n");

        std::string name  = readLine("  Name (partial)      : ", false);
        std::string email = readLine("  Email (partial)     : ", false);
        std::string idNo  = readLine("  ID number (partial) : ", false);
        int t = menu("User type", userTypes(), "Any");
        int s = menu("Status", userStatuses(), "Any");

        if (name.empty() && email.empty() && idNo.empty() && t == 0 && s == 0) {
            error("Enter at least one criterion.");
            waitEnter();
            continue;
        }

        std::vector<UserRec> result;
        const std::vector<UserRec>& all = sampleUsers();
        for (size_t i = 0; i < all.size(); ++i) {
            const UserRec& u = all[i];
            if (!name.empty()  && !containsText(u.name, name))   continue;
            if (!email.empty() && !containsText(u.email, email)) continue;
            if (!idNo.empty()  && !containsText(u.idNo, idNo))   continue;
            if (t != 0 && u.type != userTypes()[t - 1])          continue;
            if (s != 0 && u.status != userStatuses()[s - 1])     continue;
            result.push_back(u);
        }
        std::sort(result.begin(), result.end(), byName);

        std::cout << "\n";
        if (result.empty()) {
            error("No matching user found.");
        } else {
            showUserTable(result);
            std::cout << "  " << result.size() << " record(s), sorted by name A-Z.\n";
        }
        again = !confirm("Finished searching?");
    }
}


void SportsFacilityBooking::runUserManagement() {
    if (!requireAdmin(USER_CRUMB)) return;
    while (true) {
        clearScreen();
        banner(USER_CRUMB);
        title("User Management");
        std::vector<std::string> opts;
        opts.push_back("1.1 Add User");
        opts.push_back("1.2 View User");
        opts.push_back("1.3 Update User");
        opts.push_back("1.4 Delete User");
        opts.push_back("1.5 Search User");
        switch (menu("Select a function", opts, "Back to Main Home Screen")) {
            case 0: return;
            case 1: addUser();     break;
            case 2: viewUsers();   break;
            case 3: updateUser();  break;
            case 4: deleteUser();  break;
            case 5: searchUsers(); break;
        }
    }
}

// FacilityUI.cpp - screens for the Facility Management module




const std::string FAC_CRUMB = "Home > Facility Management";

std::vector<std::string> typeNames() {
    std::vector<std::string> v;
    const std::vector<FacilityTypeRec>& t = sampleTypes();
    for (size_t i = 0; i < t.size(); ++i) v.push_back(t[i].name);
    return v;
}

std::vector<std::string> statuses() {
    std::vector<std::string> v;
    v.push_back("Available"); v.push_back("Maintenance"); v.push_back("Closed");
    return v;
}


void showFacilityTable(const std::vector<FacilityRec>& list) {
    std::vector<std::vector<std::string> > rows;
    for (size_t i = 0; i < list.size(); ++i) {
        const FacilityRec& f = list[i];
        std::vector<std::string> r;
        r.push_back(std::to_string(f.id));
        r.push_back(f.name);
        r.push_back(typeName(f.typeId));
        r.push_back(f.location);
        r.push_back(std::to_string(f.capacity));
        r.push_back(fmt2(f.rate));
        r.push_back(f.status);
        rows.push_back(r);
    }
    std::vector<int> w;
    w.push_back(3); w.push_back(17); w.push_back(9); w.push_back(13); w.push_back(4); w.push_back(7); w.push_back(11);
    std::vector<std::string> h;
    h.push_back("ID"); h.push_back("Facility"); h.push_back("Type"); h.push_back("Location");
    h.push_back("Cap."); h.push_back("RM/hour"); h.push_back("Status");
    printTable(h, rows, w);
}

bool byFacilityName(const FacilityRec& a, const FacilityRec& b) { return lower(a.name) < lower(b.name); }

// ---- 2.1 Add Facility ----
void SportsFacilityBooking::addFacility() {
    clearScreen();
    banner(FAC_CRUMB + " > Add Facility");
    title("Add Facility");
    info("Fields marked * are required.\n");

    int t = menu("Facility type *", typeNames(), "Cancel");
    if (t == 0) return;
    std::string name = readLine("  Facility name *        : ");
    std::string loc  = readLine("  Location *             : ");
    int cap          = readInt("  Capacity (1 or more) * : ", 1, 1000);
    double rate      = readDouble("  Hourly rate (RM) *     : ", 0.0, true);
    std::cout << "  Status                 : Available (default)\n\n";

    line('-');
    std::cout << "  " << name << " | " << typeNames()[t - 1] << " | " << loc << " | capacity " << cap
              << " | RM " << fmt2(rate) << " per hour\n";
    line('-');
    if (confirm("Save this facility?")) { success("Facility added successfully."); demoNote(); }
    else info("Cancelled.");
    waitEnter();
}

// ---- 2.2 View Facility ----
void SportsFacilityBooking::viewFacilities() {
    clearScreen();
    banner(FAC_CRUMB + " > View Facility");
    title("Facility List");
    showFacilityTable(sampleFacilities());
    waitEnter();
}

// ---- 2.3 Update Facility ----
void SportsFacilityBooking::updateFacility() {
    clearScreen();
    banner(FAC_CRUMB + " > Update Facility");
    title("Update Facility");
    showFacilityTable(sampleFacilities());
    int id = readInt("\n  Enter FacilityID to update (0 to cancel): ", 0, 99999);
    if (id == 0) return;
    const FacilityRec* f = findFacility(id);
    if (!f) { error("Facility not found."); waitEnter(); return; }

    info("Press Enter to keep the current value.\n");
    std::string name = readLineDefault("  Facility name", f->name);
    std::string loc  = readLineDefault("  Location", f->location);
    double rate = f->rate;
    while (true) {
        std::string s = readLine("  Hourly rate (RM) [" + fmt2(f->rate) + "] : ", false);
        if (s.empty()) break;
        char* end = 0;
        double v = std::strtod(s.c_str(), &end);
        if (*end == '\0' && v > 0) { rate = v; break; }
        error("Rate must be greater than 0.");
    }
    int st = menu("Status (current: " + f->status + ")", statuses(), "Keep current");
    info("A new rate applies to new bookings only.");
    if (confirm("Save changes?")) { success("Facility updated successfully."); demoNote(); }
    else info("Cancelled.");
    (void)name; (void)loc; (void)rate; (void)st;
    waitEnter();
}

// ---- 2.4 Delete Facility ----
void SportsFacilityBooking::deleteFacility() {
    clearScreen();
    banner(FAC_CRUMB + " > Delete Facility");
    title("Delete Facility");
    showFacilityTable(sampleFacilities());
    int id = readInt("\n  Enter FacilityID to delete (0 to cancel): ", 0, 99999);
    if (id == 0) return;
    const FacilityRec* f = findFacility(id);
    if (!f) { error("Facility not found."); waitEnter(); return; }

    if (facilityHasBookings(f->id)) {
        info("This facility has booking records, so the record is kept for history.");
        if (confirm("Set Status = 'Closed' instead of deleting?")) { success("Facility closed."); demoNote(); }
        else info("Cancelled.");
    } else {
        if (confirm("Confirm deletion?")) { success("Facility deleted successfully."); demoNote(); }
        else info("Cancelled.");
    }
    waitEnter();
}

// ---- 2.5 Search Facility (multi-criteria, partial match) ----
void SportsFacilityBooking::searchFacilities() {
    bool again = true;
    while (again) {
        clearScreen();
        banner(FAC_CRUMB + " > Search Facility");
        title("Search Facility");
        info("Fill in any criteria. Press Enter to skip a criterion.\n");

        std::string name = readLine("  Facility name (partial) : ", false);
        std::string loc  = readLine("  Location (partial)      : ", false);
        std::string rf   = readLine("  Rate from (RM)          : ", false);
        std::string rt   = readLine("  Rate to (RM)            : ", false);
        int t = menu("Facility type", typeNames(), "Any");
        int s = menu("Status", statuses(), "Any");

        char* e1 = 0; char* e2 = 0;
        double from = rf.empty() ? 0 : std::strtod(rf.c_str(), &e1);
        double to   = rt.empty() ? 1e9 : std::strtod(rt.c_str(), &e2);
        if ((!rf.empty() && *e1 != '\0') || (!rt.empty() && *e2 != '\0') || from > to) {
            error("Invalid rate range.");
            waitEnter();
            continue;
        }
        if (name.empty() && loc.empty() && rf.empty() && rt.empty() && t == 0 && s == 0) {
            error("Enter at least one criterion.");
            waitEnter();
            continue;
        }

        std::vector<FacilityRec> result;
        const std::vector<FacilityRec>& all = sampleFacilities();
        for (size_t i = 0; i < all.size(); ++i) {
            const FacilityRec& f = all[i];
            if (!name.empty() && !containsText(f.name, name))     continue;
            if (!loc.empty()  && !containsText(f.location, loc))  continue;
            if (f.rate < from || f.rate > to)                     continue;
            if (t != 0 && typeName(f.typeId) != typeNames()[t - 1]) continue;
            if (s != 0 && f.status != statuses()[s - 1])          continue;
            result.push_back(f);
        }
        std::sort(result.begin(), result.end(), byFacilityName);

        std::cout << "\n";
        if (result.empty()) error("No matching facility found.");
        else {
            showFacilityTable(result);
            std::cout << "  " << result.size() << " record(s), sorted by facility name A-Z.\n";
        }
        again = !confirm("Finished searching?");
    }
}

// ---- 2.6 Record Facility Damage ----
void SportsFacilityBooking::recordDamage() {
    clearScreen();
    banner(FAC_CRUMB + " > Record Facility Damage");
    title("Record Facility Damage");

    int id = readInt("  Enter BookingID (0 to cancel): ", 0, 999999);
    if (id == 0) return;
    const BookingRec* b = findBooking(id);
    if (!b) { error("Booking detail not found."); waitEnter(); return; }
    if (b->status != "Confirmed" && b->status != "Completed") {
        error("Damage cannot be recorded for this booking.");
        waitEnter();
        return;
    }
    const FacilityRec* f = findFacility(b->facilityId);
    const UserRec* u = findUserByIdNo(b->ownerId);

    std::cout << "\n  Facility : " << f->name
              << "\n  User     : " << (u ? u->name : b->ownerId)
              << "\n  Session  : " << b->date << "  " << slotsText(*b)
              << "\n  Status   : " << b->status << "\n\n";

    std::string date = readDate("  Damage date (DD/MM/YYYY) * : ", true, true);
    while (dateKey(date) > dateKey(today())) {
        error("Damage date cannot be later than today.");
        date = readDate("  Damage date (DD/MM/YYYY) * : ", true, true);
    }
    std::string desc;
    while (true) {
        desc = readLine("  Description (max 200) *    : ");
        if (desc.size() <= 200) break;
        error("Description is too long (max 200 characters).");
    }
    double fine = readDouble("  Fine amount (RM) *         : ", 0.0, false);

    std::cout << "\n";
    info("On save: the damage is recorded (fine = Unpaid) and");
    info("the facility is set to 'Maintenance' so it cannot be booked.");
    if (confirm("Record this damage? Fine RM " + fmt2(fine))) {
        success("Damage recorded. " + f->name + " is now under Maintenance.");
        demoNote();
    } else info("Cancelled.");
    waitEnter();
}

// ---- 2.7 Mark Facility Repaired ----
void SportsFacilityBooking::markRepaired() {
    clearScreen();
    banner(FAC_CRUMB + " > Mark Facility Repaired");
    title("Mark Facility Repaired");

    std::vector<FacilityRec> list;
    const std::vector<FacilityRec>& all = sampleFacilities();
    for (size_t i = 0; i < all.size(); ++i)
        if (all[i].status == "Maintenance") list.push_back(all[i]);
    if (list.empty()) { error("No facility under maintenance."); waitEnter(); return; }

    showFacilityTable(list);
    int id;
    const FacilityRec* f = 0;
    while (true) {
        id = readInt("\n  Enter FacilityID to mark as repaired (0 to cancel): ", 0, 99999);
        if (id == 0) return;
        f = findFacility(id);
        if (f && f->status == "Maintenance") break;
        error("That facility is not under maintenance.");
    }
    if (confirm("Confirm that the repair of " + f->name + " is completed?")) {
        success(f->name + " is now Available and can be booked again.");
        demoNote();
    } else info("Update cancelled.");
    waitEnter();
}


void SportsFacilityBooking::runFacilityManagement() {
    while (true) {
        clearScreen();
        banner(FAC_CRUMB);
        title("Facility Management");
        info("Everyone can view and search. Add, update, delete and damage functions are Admin only.");
        std::vector<std::string> opts;
        opts.push_back("2.1 Add Facility          (Admin)");
        opts.push_back("2.2 View Facility");
        opts.push_back("2.3 Update Facility       (Admin)");
        opts.push_back("2.4 Delete Facility       (Admin)");
        opts.push_back("2.5 Search Facility");
        opts.push_back("2.6 Record Facility Damage (Admin)");
        opts.push_back("2.7 Mark Facility Repaired (Admin)");
        int c = menu("Select a function", opts, "Back to Main Home Screen");
        if (c == 0) return;
        if ((c == 1 || c == 3 || c == 4 || c == 6 || c == 7) && !requireAdmin(FAC_CRUMB)) continue;
        switch (c) {
            case 1: addFacility();        break;
            case 2: viewFacilities();     break;
            case 3: updateFacility();     break;
            case 4: deleteFacility();     break;
            case 5: searchFacilities();   break;
            case 6: recordDamage();       break;
            case 7: markRepaired();       break;
        }
    }
}

// BookingUI.cpp - screens for the Booking Management module




const std::string BOOK_CRUMB = "Home > Booking Management";
const double LATE_MULTIPLIER = 1.5;


bool canSee(const BookingRec& b) { return g_session.isAdmin() || b.ownerId == g_session.idNumber; }

bool newestFirst(const BookingRec& a, const BookingRec& b) { return dateKey(a.date) > dateKey(b.date); }

void showBookingTable(const std::vector<BookingRec>& list) {
    std::vector<std::vector<std::string> > rows;
    for (size_t i = 0; i < list.size(); ++i) {
        const BookingRec& b = list[i];
        const FacilityRec* f = findFacility(b.facilityId);
        std::vector<std::string> r;
        r.push_back(std::to_string(b.id));
        r.push_back(f ? f->name : "?");
        r.push_back(b.date);
        r.push_back(slotsText(b));
        r.push_back(fmt2(b.total));
        r.push_back(b.status);
        r.push_back(b.ownerId);
        rows.push_back(r);
    }
    std::vector<int> w;
    w.push_back(5); w.push_back(17); w.push_back(10); w.push_back(11); w.push_back(7); w.push_back(9); w.push_back(10);
    std::vector<std::string> h;
    h.push_back("ID"); h.push_back("Facility"); h.push_back("Date"); h.push_back("Time");
    h.push_back("RM"); h.push_back("Status"); h.push_back("Booked by");
    printTable(h, rows, w);
}

void showSlotTable(const FacilityRec& f, const std::string& date, int exceptId = 0) {
    std::vector<std::vector<std::string> > rows;
    const std::vector<SlotRec>& slots = sampleSlots();
    for (size_t i = 0; i < slots.size(); ++i) {
        std::vector<std::string> r;
        r.push_back(std::to_string(slots[i].id));
        r.push_back(slots[i].start + " - " + slots[i].end);
        r.push_back(isSlotBooked(f.id, date, slots[i].id, exceptId) ? "Booked" : "Free");
        rows.push_back(r);
    }
    std::vector<int> w; w.push_back(4); w.push_back(13); w.push_back(8);
    std::vector<std::string> h; h.push_back("Slot"); h.push_back("Time"); h.push_back("Status");
    std::cout << "  " << f.name << " on " << date << "\n";
    printTable(h, rows, w);
}

// Lists facilities and lets the user pick one. Returns 0 if cancelled.
const FacilityRec* chooseFacility(bool availableOnly) {
    std::vector<std::vector<std::string> > rows;
    const std::vector<FacilityRec>& all = sampleFacilities();
    for (size_t i = 0; i < all.size(); ++i) {
        std::vector<std::string> r;
        r.push_back(std::to_string(all[i].id));
        r.push_back(all[i].name);
        r.push_back(typeName(all[i].typeId));
        r.push_back(fmt2(all[i].rate));
        r.push_back(all[i].status);
        rows.push_back(r);
    }
    std::vector<int> w; w.push_back(3); w.push_back(17); w.push_back(9); w.push_back(7); w.push_back(11);
    std::vector<std::string> h; h.push_back("ID"); h.push_back("Facility"); h.push_back("Type");
    h.push_back("RM/hour"); h.push_back("Status");
    printTable(h, rows, w);
    while (true) {
        int id = readInt("\n  Select facility ID (0 to cancel): ", 0, 99999);
        if (id == 0) return 0;
        const FacilityRec* f = findFacility(id);
        if (!f) { error("Facility not found."); continue; }
        if (availableOnly && f->status != "Available") { error("Facility not available."); continue; }
        return f;
    }
}

// Reads slot numbers such as "1,2" and checks them. Returns false if cancelled.
bool pickSlots(const FacilityRec& f, const std::string& date, int exceptId, std::vector<int>& picks) {
    while (true) {
        std::string in = readLine("\n  Select slot numbers, e.g. 1,2 (0 to cancel) *: ");
        if (in == "0") return false;
        for (size_t i = 0; i < in.size(); ++i) if (in[i] == ',') in[i] = ' ';
        std::istringstream ss(in);
        std::set<int> chosen;
        std::string tok;
        bool ok = true;
        while (ss >> tok) {
            int n = std::atoi(tok.c_str());
            if (n < 1 || n > static_cast<int>(sampleSlots().size())) { ok = false; break; }
            chosen.insert(n);
        }
        if (!ok || chosen.empty()) { error("Invalid slot selection."); continue; }
        bool taken = false;
        for (std::set<int>::iterator it = chosen.begin(); it != chosen.end(); ++it)
            if (isSlotBooked(f.id, date, *it, exceptId)) taken = true;
        if (taken) { error("Slot already booked. Please choose free slots."); continue; }
        picks.assign(chosen.begin(), chosen.end());
        return true;
    }
}

double showFeeTable(const FacilityRec& f, const std::string& date, const std::vector<int>& picks) {
    std::vector<std::vector<std::string> > rows;
    double total = 0;
    for (size_t i = 0; i < picks.size(); ++i) {
        double fee = f.rate * 1.0;            // every slot is one hour: fee = hourly rate x hours
        total += fee;
        std::vector<std::string> r;
        r.push_back(date);
        r.push_back(slotLabel(picks[i]));
        r.push_back("1.00");
        r.push_back(fmt2(f.rate));
        r.push_back(fmt2(fee));
        rows.push_back(r);
    }
    std::vector<int> w; w.push_back(10); w.push_back(11); w.push_back(5); w.push_back(7); w.push_back(8);
    std::vector<std::string> h; h.push_back("Date"); h.push_back("Time"); h.push_back("Hours");
    h.push_back("Rate"); h.push_back("Fee (RM)");
    printTable(h, rows, w);
    std::cout << "  Total fee: RM " << fmt2(total) << "\n";
    return total;
}

// Finds a booking the signed-in user may work with. Returns 0 after showing an error.
const BookingRec* askBooking(const std::string& prompt) {
    int id = readInt(prompt, 0, 999999);
    if (id == 0) return 0;
    const BookingRec* b = findBooking(id);
    if (!b || !canSee(*b)) { error("Booking not found."); waitEnter(); return 0; }
    return b;
}

// ---- 3.1 Make Booking ----
void SportsFacilityBooking::makeBooking() {
    clearScreen();
    banner(BOOK_CRUMB + " > Make Booking");
    title("Make Booking");
    info("Step 1 of 3: choose an available facility.");
    const FacilityRec* f = chooseFacility(true);
    if (!f) return;

    info("\nStep 2 of 3: choose the date and time slots.");
    std::string date = readDate("  Booking date (DD/MM/YYYY) *: ", false, true);
    std::cout << "\n";
    showSlotTable(*f, date);
    std::vector<int> picks;
    if (!pickSlots(*f, date, 0, picks)) return;

    info("\nStep 3 of 3: review and confirm.");
    std::cout << "\n  " << f->name << "\n";
    showFeeTable(*f, date, picks);
    if (confirm("Confirm booking?")) {
        success("Booking confirmed. Your Booking ID is 1031.");
        demoNote();
    } else info("Selection discarded.");
    waitEnter();
}

// ---- 3.2 View Booking ----
void SportsFacilityBooking::viewBookings() {
    clearScreen();
    banner(BOOK_CRUMB + " > View Booking");
    title(g_session.isAdmin() ? "All Bookings" : "My Bookings");
    std::vector<BookingRec> list;
    const std::vector<BookingRec>& all = sampleBookings();
    for (size_t i = 0; i < all.size(); ++i) if (canSee(all[i])) list.push_back(all[i]);
    if (list.empty()) { error("No bookings found."); waitEnter(); return; }
    std::sort(list.begin(), list.end(), newestFirst);
    showBookingTable(list);
    std::cout << "  " << list.size() << " record(s), newest first.\n";
    waitEnter();
}

// ---- 3.3 Update Booking ----
void SportsFacilityBooking::updateBooking() {
    clearScreen();
    banner(BOOK_CRUMB + " > Update Booking");
    title("Update Booking");
    const BookingRec* b = askBooking("  Enter BookingID to update (0 to cancel): ");
    if (!b) return;
    if (b->status != "Confirmed" || dateKey(b->date) < dateKey(today())) {
        error("Booking cannot be changed (must be Confirmed and not in the past).");
        waitEnter();
        return;
    }
    const FacilityRec* f = findFacility(b->facilityId);
    std::vector<BookingRec> one(1, *b);
    showBookingTable(one);

    info("\nChoose the new date and time slots (same facility: " + f->name + ").");
    std::string date = readDate("  New booking date (DD/MM/YYYY) *: ", false, true);
    std::cout << "\n";
    showSlotTable(*f, date, b->id);
    std::vector<int> picks;
    if (!pickSlots(*f, date, b->id, picks)) return;
    std::cout << "\n";
    showFeeTable(*f, date, picks);
    if (confirm("Save changes?")) { success("Booking updated successfully."); demoNote(); }
    else info("Cancelled.");
    waitEnter();
}

// ---- 3.4 Cancel Booking ----
void SportsFacilityBooking::cancelBooking() {
    clearScreen();
    banner(BOOK_CRUMB + " > Cancel Booking");
    title("Cancel Booking");
    const BookingRec* b = askBooking("  Enter BookingID to cancel (0 to cancel): ");
    if (!b) return;
    std::vector<BookingRec> one(1, *b);
    showBookingTable(one);
    if (b->status != "Confirmed") { error("Booking already cancelled or completed."); waitEnter(); return; }
    if (b->hasDamage) { error("Booking with damage record cannot be cancelled."); waitEnter(); return; }
    if (confirm("Confirm cancellation?")) {
        success("Booking cancelled. The slots are free for other users again.");
        demoNote();
    } else info("Cancellation aborted.");
    waitEnter();
}

// ---- 3.5 Search Booking (multi-criteria) ----
void SportsFacilityBooking::searchBookings() {
    bool again = true;
    while (again) {
        clearScreen();
        banner(BOOK_CRUMB + " > Search Booking");
        title("Search Booking");
        info("Fill in any criteria. Press Enter to skip a criterion.");
        if (!g_session.isAdmin()) info("You can only search your own bookings.");
        std::cout << "\n";

        std::string idText = readLine("  Booking ID                : ", false);
        std::string owner;
        if (g_session.isAdmin()) owner = readLine("  User ID number (partial)  : ", false);
        std::string from = readDate("  Date from (DD/MM/YYYY)    : ", true, false);
        std::string to   = readDate("  Date to   (DD/MM/YYYY)    : ", true, false);
        std::vector<std::string> st;
        st.push_back("Confirmed"); st.push_back("Cancelled"); st.push_back("Completed");
        int s = menu("Status", st, "Any");
        const FacilityRec* f = 0;
        std::cout << "\n";
        info("Facility filter: enter a facility ID, or press Enter for any.");
        std::string fid = readLine("  Facility ID               : ", false);
        if (!fid.empty()) {
            f = findFacility(std::atoi(fid.c_str()));
            if (!f) { error("Facility not found."); waitEnter(); continue; }
        }

        if (!from.empty() && !to.empty() && dateKey(from) > dateKey(to)) {
            error("Invalid date range.");
            waitEnter();
            continue;
        }
        if (idText.empty() && owner.empty() && from.empty() && to.empty() && s == 0 && !f) {
            error("Enter at least one criterion.");
            waitEnter();
            continue;
        }

        std::vector<BookingRec> result;
        const std::vector<BookingRec>& all = sampleBookings();
        for (size_t i = 0; i < all.size(); ++i) {
            const BookingRec& b = all[i];
            if (!canSee(b)) continue;
            if (!idText.empty() && std::to_string(b.id) != idText) continue;
            if (!owner.empty() && !containsText(b.ownerId, owner)) continue;
            if (!from.empty() && dateKey(b.date) < dateKey(from)) continue;
            if (!to.empty() && dateKey(b.date) > dateKey(to)) continue;
            if (s != 0 && b.status != st[s - 1]) continue;
            if (f && b.facilityId != f->id) continue;
            result.push_back(b);
        }
        std::sort(result.begin(), result.end(), newestFirst);

        std::cout << "\n";
        if (result.empty()) error("No matching booking found.");
        else {
            showBookingTable(result);
            std::cout << "  " << result.size() << " record(s), newest first.\n";
        }
        again = !confirm("Finished searching?");
    }
}

// ---- 3.6 Check Facility Availability ----
void SportsFacilityBooking::checkAvailability() {
    clearScreen();
    banner(BOOK_CRUMB + " > Check Facility Availability");
    title("Check Facility Availability");
    const FacilityRec* f = chooseFacility(false);
    if (!f) return;
    std::string date = readDate("  Date (DD/MM/YYYY) *: ", false, true);
    std::cout << "\n";
    if (f->status != "Available") {
        error("Facility not available (status: " + f->status + ").");
        waitEnter();
        return;
    }
    showSlotTable(*f, date);
    waitEnter();
}

// ---- 3.7 Prevent Double Booking (runs automatically inside Make / Update Booking) ----
void SportsFacilityBooking::preventDoubleBooking() {
    clearScreen();
    banner(BOOK_CRUMB + " > Prevent Double Booking");
    title("Prevent Double Booking");
    info("This check runs automatically when a booking is made or changed.");
    info("Try it here: pick a facility, a date and one slot.\n");
    const FacilityRec* f = chooseFacility(false);
    if (!f) return;
    std::string date = readDate("  Date (DD/MM/YYYY) *: ", false, true);
    std::cout << "\n";
    showSlotTable(*f, date);
    int slot = readInt("\n  Slot number to test (0 to cancel): ", 0, static_cast<int>(sampleSlots().size()));
    if (slot == 0) return;
    if (isSlotBooked(f->id, date, slot)) {
        error("Double booking not allowed. " + f->name + " is already booked for " + slotLabel(slot) + " on " + date + ".");
    } else {
        success("No existing record found. The booking can continue.");
    }
    waitEnter();
}

// ---- 3.8 Calculate Booking Fee (runs automatically inside Make / Update Booking) ----
void SportsFacilityBooking::calculateFee() {
    clearScreen();
    banner(BOOK_CRUMB + " > Calculate Booking Fee");
    title("Calculate Booking Fee");
    info("The fee is calculated automatically. Fee = hourly rate x slot hours.");
    info("Late fees recorded later (function 3.9) are added to the total.\n");
    const FacilityRec* f = chooseFacility(false);
    if (!f) return;
    std::string date = readDate("  Date (DD/MM/YYYY) *: ", true, true);
    std::cout << "\n";
    showSlotTable(*f, date);
    std::vector<int> picks;
    if (!pickSlots(*f, date, 0, picks)) return;
    std::cout << "\n";
    showFeeTable(*f, date, picks);
    waitEnter();
}

// ---- 3.9 Record Late Use ----
void SportsFacilityBooking::recordLateUse() {
    clearScreen();
    banner(BOOK_CRUMB + " > Record Late Use");
    title("Record Late Use");
    int id = readInt("  Enter BookingID (0 to cancel): ", 0, 999999);
    if (id == 0) return;
    const BookingRec* b = findBooking(id);
    if (!b) { error("Booking not found."); waitEnter(); return; }
    if (b->status != "Confirmed" || dateKey(b->date) > dateKey(today())) {
        error("Late use cannot be recorded (booking must be Confirmed and the session already started).");
        waitEnter();
        return;
    }
    const FacilityRec* f = findFacility(b->facilityId);
    std::vector<BookingRec> one(1, *b);
    showBookingTable(one);

    int slotId = b->slots[0];
    if (b->slots.size() > 1) {
        std::vector<std::string> opts;
        for (size_t i = 0; i < b->slots.size(); ++i) opts.push_back(slotLabel(b->slots[i]));
        int c = menu("Which session ran late?", opts, "Cancel");
        if (c == 0) return;
        slotId = b->slots[c - 1];
    }
    const SlotRec* slot = findSlot(slotId);

    std::string actual = readTime("\n  Actual end time (HH:MM) *: ");
    int startMin = timeMinutes(slot->start);
    int endMin = timeMinutes(slot->end);
    int actualMin = timeMinutes(actual);
    while (actualMin <= startMin) {
        error("Actual end time must be later than the slot start time (" + slot->start + ").");
        actual = readTime("  Actual end time (HH:MM) *: ");
        actualMin = timeMinutes(actual);
    }

    std::cout << "\n";
    line('-');
    if (actualMin <= endMin) {
        std::cout << "  Slot ends " << slot->end << ". Finished on time.\n";
        line('-');
        if (confirm("Save the actual end time? Late fee will be RM 0.00")) { success("No late fee charged."); demoNote(); }
    } else {
        int late = actualMin - endMin;
        double fee = late * (f->rate / 60.0) * LATE_MULTIPLIER;
        std::cout << "  Slot end time : " << slot->end
                  << "\n  Late by       : " << late << " minutes"
                  << "\n  Late fee      : " << late << " x (RM " << fmt2(f->rate) << " / 60) x " << LATE_MULTIPLIER
                  << " = RM " << fmt2(fee)
                  << "\n  New total fee : RM " << fmt2(b->total) << " + RM " << fmt2(fee)
                  << " = RM " << fmt2(b->total + fee) << "\n";
        line('-');
        if (confirm("Save the late fee?")) { success("Late fee of RM " + fmt2(fee) + " charged."); demoNote(); }
        else info("Cancelled.");
    }
    waitEnter();
}


void SportsFacilityBooking::runBookingManagement() {
    while (true) {
        clearScreen();
        banner(BOOK_CRUMB);
        title("Booking Management");
        info("3.7 and 3.8 run automatically inside Make Booking and Update Booking.");
        std::vector<std::string> opts;
        opts.push_back("3.1 Make Booking");
        opts.push_back("3.2 View Booking");
        opts.push_back("3.3 Update Booking");
        opts.push_back("3.4 Cancel Booking");
        opts.push_back("3.5 Search Booking");
        opts.push_back("3.6 Check Facility Availability");
        opts.push_back("3.7 Prevent Double Booking (automatic)");
        opts.push_back("3.8 Calculate Booking Fee  (automatic)");
        opts.push_back("3.9 Record Late Use        (Admin)");
        int c = menu("Select a function", opts, "Back to Main Home Screen");
        if (c == 0) return;
        if (c == 9 && !requireAdmin(BOOK_CRUMB)) continue;
        switch (c) {
            case 1: makeBooking();         break;
            case 2: viewBookings();        break;
            case 3: updateBooking();       break;
            case 4: cancelBooking();       break;
            case 5: searchBookings();      break;
            case 6: checkAvailability();   break;
            case 7: preventDoubleBooking();break;
            case 8: calculateFee();        break;
            case 9: recordLateUse();       break;
        }
    }
}

// ReportUI.cpp - screens for the Reporting module.
// The numbers in the reports are fixed sample data; they only show the layout.




const std::string REP_CRUMB = "Home > Reporting";

struct ReportRow {
    int facilityId;
    int bookings;
    double bookedHours;
    double availableHours;
    double fees;
    double lateFees;
    int damages;
    double fines;
};

const std::vector<ReportRow>& sampleReport() {
    static std::vector<ReportRow> v;
    if (v.empty()) {
        ReportRow a[] = {
            {1, 45, 60, 240, 600.00, 25.00, 2, 40.00},
            {2, 40, 52, 240, 520.00, 12.50, 4, 80.00},
            {3, 30, 45, 240, 1800.00, 60.00, 6, 480.00},
            {4, 20, 24, 240, 360.00, 0.00, 5, 250.00},
            {5, 60, 120, 240, 600.00, 0.00, 1, 15.00}};
        v.assign(a, a + 5);
    }
    return v;
}

struct Params {
    std::string from, to;
    int facilityId;     // 0 = all
    int typeId;         // 0 = all
};

// ---- date helpers for the time-range menu (used by the Reporting module only) ----
std::string dateFromToday(int dayOffset) {
    std::time_t t = std::time(0);
    std::tm tmv = *std::localtime(&t);
    tmv.tm_mday += dayOffset;
    tmv.tm_hour = 12;                 // midday avoids daylight-saving edge cases
    std::mktime(&tmv);                // normalises the date
    char buf[16];
    std::strftime(buf, sizeof(buf), "%d/%m/%Y", &tmv);
    return buf;
}

std::string startOfMonth() {
    std::time_t t = std::time(0);
    std::tm tmv = *std::localtime(&t);
    char buf[32];
    std::snprintf(buf, sizeof(buf), "01/%02d/%04d", tmv.tm_mon + 1, tmv.tm_year + 1900);
    return buf;
}

std::string startOfYear() {
    std::time_t t = std::time(0);
    std::tm tmv = *std::localtime(&t);
    char buf[32];
    std::snprintf(buf, sizeof(buf), "01/01/%04d", tmv.tm_year + 1900);
    return buf;
}

// Select the time range for a report. Returns false if the admin chooses Back.
bool selectTimeRange(Params& p) {
    std::vector<std::string> opts;
    opts.push_back("Today");
    opts.push_back("Last 7 days");
    opts.push_back("This month");
    opts.push_back("This year");
    opts.push_back("Custom range (enter start and end date)");
    int c = menu("Select time range", opts, "Back to report menu");
    switch (c) {
        case 0: return false;
        case 1: p.from = today();            p.to = today(); break;
        case 2: p.from = dateFromToday(-6);  p.to = today(); break;
        case 3: p.from = startOfMonth();     p.to = today(); break;
        case 4: p.from = startOfYear();      p.to = today(); break;
        case 5:
            while (true) {
                p.from = readDate("  Start date (DD/MM/YYYY) *: ", true, true);
                p.to   = readDate("  End date   (DD/MM/YYYY) *: ", true, true);
                if (dateKey(p.from) <= dateKey(p.to)) break;
                error("Invalid date range. The start date must not be later than the end date.");
            }
            break;
    }
    info("Selected period: " + p.from + " to " + p.to + "\n");
    return true;
}

bool askParams(Params& p) {
    if (!selectTimeRange(p)) return false;
    info("Facility and type filters are optional.\n");
    p.facilityId = 0; p.typeId = 0;

    std::vector<std::string> fnames;
    const std::vector<FacilityRec>& fs = sampleFacilities();
    for (size_t i = 0; i < fs.size(); ++i) fnames.push_back(fs[i].name);
    int f = menu("Facility (optional)", fnames, "All facilities");
    if (f != 0) p.facilityId = fs[f - 1].id;

    std::vector<std::string> tnames;
    const std::vector<FacilityTypeRec>& ts = sampleTypes();
    for (size_t i = 0; i < ts.size(); ++i) tnames.push_back(ts[i].name);
    int t = menu("Facility type (optional)", tnames, "All types");
    if (t != 0) p.typeId = ts[t - 1].id;
    return true;
}

std::vector<ReportRow> filtered(const Params& p) {
    std::vector<ReportRow> out;
    const std::vector<ReportRow>& all = sampleReport();
    for (size_t i = 0; i < all.size(); ++i) {
        const FacilityRec* f = findFacility(all[i].facilityId);
        if (p.facilityId != 0 && all[i].facilityId != p.facilityId) continue;
        if (p.typeId != 0 && (!f || f->typeId != p.typeId)) continue;
        out.push_back(all[i]);
    }
    return out;
}

void reportHeader(const std::string& name, const Params& p) {
    std::cout << "\n";
    line('=');
    std::cout << "  " << bold(name) << "\n";
    std::cout << "  Period    : " << p.from << " to " << p.to << "\n";
    std::cout << "  Filters   : "
              << (p.facilityId ? findFacility(p.facilityId)->name : "All facilities") << ", "
              << (p.typeId ? typeName(p.typeId) : "All types") << "\n";
    std::cout << "  Generated : " << today() << "   (sample data, cancelled bookings excluded)\n";
    line('=');
}

std::string facName(const ReportRow& r) { return findFacility(r.facilityId)->name; }

bool moreBookings(const ReportRow& a, const ReportRow& b)  { return a.bookings > b.bookings; }
double usage(const ReportRow& r)                           { return r.bookedHours / r.availableHours * 100.0; }
bool moreUsage(const ReportRow& a, const ReportRow& b)     { return usage(a) > usage(b); }
double totalFees(const ReportRow& r)                       { return r.fees + r.lateFees; }
bool moreFees(const ReportRow& a, const ReportRow& b)      { return totalFees(a) > totalFees(b); }
double damageRate(const ReportRow& r)                      { return r.damages * 100.0 / r.bookings; }
bool moreDamage(const ReportRow& a, const ReportRow& b)    { return damageRate(a) > damageRate(b); }

// Common flow: header screen, ask parameters, check the result is not empty.
bool prepare(const std::string& crumb, const std::string& name, Params& p, std::vector<ReportRow>& rows) {
    clearScreen();
    banner(REP_CRUMB + " > " + crumb);
    title(name);
    if (!askParams(p)) return false;       // Back chosen in the time-range menu
    rows = filtered(p);
    if (rows.empty()) { error("No data in this period."); waitEnter(); return false; }
    reportHeader(name, p);
    return true;
}

// ---- 4.1 Booking Report ----
void SportsFacilityBooking::bookingReport() {
    Params p; std::vector<ReportRow> rows;
    if (!prepare("Booking Report", "Booking Report", p, rows)) return;
    std::sort(rows.begin(), rows.end(), moreBookings);
    std::vector<std::vector<std::string> > t;
    int sum = 0;
    for (size_t i = 0; i < rows.size(); ++i) {
        std::vector<std::string> r;
        r.push_back(std::to_string(i + 1));
        r.push_back(facName(rows[i]));
        r.push_back(std::to_string(rows[i].bookings));
        r.push_back(i == 0 ? "<- most booked" : "");
        t.push_back(r);
        sum += rows[i].bookings;
    }
    std::vector<int> w; w.push_back(4); w.push_back(18); w.push_back(8); w.push_back(15);
    std::vector<std::string> h; h.push_back("Rank"); h.push_back("Facility"); h.push_back("Bookings"); h.push_back("");
    printTable(h, t, w);
    std::cout << "  Total bookings: " << sum << "\n";
    waitEnter();
}

// ---- 4.2 Facility Usage Report ----
void SportsFacilityBooking::usageReport() {
    Params p; std::vector<ReportRow> rows;
    if (!prepare("Facility Usage Report", "Facility Usage Report", p, rows)) return;
    std::sort(rows.begin(), rows.end(), moreUsage);
    std::vector<std::vector<std::string> > t;
    for (size_t i = 0; i < rows.size(); ++i) {
        std::vector<std::string> r;
        r.push_back(std::to_string(i + 1));
        r.push_back(facName(rows[i]));
        r.push_back(fmt2(rows[i].bookedHours));
        r.push_back(fmt2(rows[i].availableHours));
        r.push_back(fmt2(usage(rows[i])) + " %");
        t.push_back(r);
    }
    std::vector<int> w; w.push_back(4); w.push_back(18); w.push_back(12); w.push_back(15); w.push_back(11);
    std::vector<std::string> h; h.push_back("Rank"); h.push_back("Facility"); h.push_back("Booked hours");
    h.push_back("Available hours"); h.push_back("Utilization");
    printTable(h, t, w);
    std::cout << "  Utilization = booked hours / available hours x 100\n";
    waitEnter();
}

// ---- 4.3 Booking Fee Report ----
void SportsFacilityBooking::feeReport() {
    Params p; std::vector<ReportRow> rows;
    if (!prepare("Booking Fee Report", "Booking Fee Report", p, rows)) return;
    std::sort(rows.begin(), rows.end(), moreFees);
    std::vector<std::vector<std::string> > t;
    double fees = 0, late = 0;
    int bookings = 0;
    for (size_t i = 0; i < rows.size(); ++i) {
        std::vector<std::string> r;
        r.push_back(facName(rows[i]));
        r.push_back(std::to_string(rows[i].bookings));
        r.push_back(fmt2(rows[i].fees));
        r.push_back(fmt2(rows[i].lateFees));
        r.push_back(fmt2(totalFees(rows[i])));
        t.push_back(r);
        fees += rows[i].fees; late += rows[i].lateFees; bookings += rows[i].bookings;
    }
    std::vector<std::string> g;
    g.push_back("GRAND TOTAL"); g.push_back(std::to_string(bookings)); g.push_back(fmt2(fees));
    g.push_back(fmt2(late)); g.push_back(fmt2(fees + late));
    t.push_back(g);
    std::vector<int> w; w.push_back(18); w.push_back(8); w.push_back(10); w.push_back(10); w.push_back(11);
    std::vector<std::string> h; h.push_back("Facility"); h.push_back("Bookings"); h.push_back("Fees (RM)");
    h.push_back("Late (RM)"); h.push_back("Total (RM)");
    printTable(h, t, w);
    waitEnter();
}

// ---- 4.4 Facility Damage Rate Report ----
void SportsFacilityBooking::damageReport() {
    Params p; std::vector<ReportRow> rows;
    if (!prepare("Facility Damage Rate Report", "Facility Damage Rate Report", p, rows)) return;
    std::sort(rows.begin(), rows.end(), moreDamage);
    std::vector<std::vector<std::string> > t;
    int damages = 0, bookings = 0;
    double fines = 0;
    for (size_t i = 0; i < rows.size(); ++i) {
        std::vector<std::string> r;
        r.push_back(std::to_string(i + 1));
        r.push_back(facName(rows[i]));
        r.push_back(std::to_string(rows[i].bookings));
        r.push_back(std::to_string(rows[i].damages));
        r.push_back(fmt2(damageRate(rows[i])) + " %");
        r.push_back(fmt2(rows[i].fines));
        t.push_back(r);
        damages += rows[i].damages; bookings += rows[i].bookings; fines += rows[i].fines;
    }
    std::vector<int> w; w.push_back(4); w.push_back(18); w.push_back(8); w.push_back(7); w.push_back(11); w.push_back(10);
    std::vector<std::string> h; h.push_back("Rank"); h.push_back("Facility"); h.push_back("Bookings");
    h.push_back("Damage"); h.push_back("Damage rate"); h.push_back("Fines (RM)");
    printTable(h, t, w);
    std::cout << "  Total: " << bookings << " bookings, " << damages << " damage records, RM "
              << fmt2(fines) << " in fines.\n";
    std::cout << "  Damage rate = damage records / bookings x 100 (highest first).\n";
    waitEnter();
}


void SportsFacilityBooking::runReporting() {
    if (!requireAdmin(REP_CRUMB)) return;
    while (true) {
        clearScreen();
        banner(REP_CRUMB);
        title("Reporting");
        std::vector<std::string> opts;
        opts.push_back("4.1 Generate Booking Report");
        opts.push_back("4.2 Generate Facility Usage Report");
        opts.push_back("4.3 Generate Booking Fee Report");
        opts.push_back("4.4 Generate Facility Damage Rate Report");
        switch (menu("Select a report", opts, "Back to Main Home Screen")) {
            case 0: return;
            case 1: bookingReport(); break;
            case 2: usageReport();   break;
            case 3: feeReport();     break;
            case 4: damageReport();  break;
        }
    }
}
