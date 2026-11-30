#define _CRT_SECURE_NO_WARNINGS
#include "../include/Date.h"
#include <ctime>

Date::Date() : y(0), m(0), d(0), set(false) {}

Date::Date(int year, int month, int day) : y(year), m(month), d(day), set(true) {}

static bool isLeap(int year) {
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

static int daysInMonth(int year, int month) {
    static const int days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && isLeap(year)) return 29;
    return days[month - 1];
}

bool Date::isValid(int year, int month, int day) {
    if (year < 1900 || year > 2999) return false;
    if (month < 1 || month > 12) return false;
    return day >= 1 && day <= daysInMonth(year, month);
}

bool Date::parse(const std::string& text, Date& out) {
    // exact format YYYY-MM-DD (10 characters)
    if (text.length() != 10 || text[4] != '-' || text[7] != '-') return false;
    for (int i = 0; i < 10; i++) {
        if (i == 4 || i == 7) continue;
        if (text[i] < '0' || text[i] > '9') return false;
    }
    int year = (text[0] - '0') * 1000 + (text[1] - '0') * 100 + (text[2] - '0') * 10 + (text[3] - '0');
    int month = (text[5] - '0') * 10 + (text[6] - '0');
    int day = (text[8] - '0') * 10 + (text[9] - '0');
    if (!isValid(year, month, day)) return false;
    out = Date(year, month, day);
    return true;
}

Date Date::systemToday() {
    std::time_t now = std::time(nullptr);
    std::tm* local = std::localtime(&now);
    return Date(local->tm_year + 1900, local->tm_mon + 1, local->tm_mday);
}

// Converts a civil date to a day count (standard days-from-civil formula).
long Date::toDayNumber() const {
    if (!set) return 0;
    int year = (m <= 2) ? y - 1 : y;
    long era = (year >= 0 ? year : year - 399) / 400;
    long yoe = year - era * 400;
    long mp = (m + 9) % 12;                               // March = 0
    long doy = (153 * mp + 2) / 5 + d - 1;
    long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

Date Date::fromDayNumber(long z) {
    z += 719468;
    long era = (z >= 0 ? z : z - 146096) / 146097;
    long doe = z - era * 146097;
    long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    long doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    long mp = (5 * doy + 2) / 153;
    int day = (int)(doy - (153 * mp + 2) / 5 + 1);
    int month = (int)(mp < 10 ? mp + 3 : mp - 9);
    int year = (int)(yoe + era * 400 + (month <= 2 ? 1 : 0));
    return Date(year, month, day);
}

Date Date::addDays(int days) const {
    return fromDayNumber(toDayNumber() + days);
}

int Date::daysUntil(const Date& other) const {
    return (int)(other.toDayNumber() - toDayNumber());
}

std::string Date::toString() const {
    if (!set) return "";
    std::string s = std::to_string(y) + "-";
    if (m < 10) s += "0";
    s += std::to_string(m) + "-";
    if (d < 10) s += "0";
    s += std::to_string(d);
    return s;
}
