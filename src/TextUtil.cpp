#define _CRT_SECURE_NO_WARNINGS
#include "../include/TextUtil.h"
#include <cmath>
#include <ctime>

std::string TextUtil::trim(const std::string& s) {
    int start = 0;
    int end = (int)s.length() - 1;
    while (start <= end && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r' || s[start] == '\n')) start++;
    while (end >= start && (s[end] == ' ' || s[end] == '\t' || s[end] == '\r' || s[end] == '\n')) end--;
    return s.substr(start, end - start + 1);
}

std::string TextUtil::toUpper(const std::string& s) {
    std::string r = s;
    for (int i = 0; i < (int)r.length(); i++)
        if (r[i] >= 'a' && r[i] <= 'z') r[i] = (char)(r[i] - 'a' + 'A');
    return r;
}

std::string TextUtil::toLower(const std::string& s) {
    std::string r = s;
    for (int i = 0; i < (int)r.length(); i++)
        if (r[i] >= 'A' && r[i] <= 'Z') r[i] = (char)(r[i] - 'A' + 'a');
    return r;
}

bool TextUtil::isDigits(const std::string& s) {
    if (s.empty()) return false;
    for (int i = 0; i < (int)s.length(); i++)
        if (s[i] < '0' || s[i] > '9') return false;
    return true;
}

bool TextUtil::parseInt(const std::string& text, int& out) {
    std::string s = trim(text);
    if (s.empty()) return false;
    int i = 0;
    bool negative = false;
    if (s[0] == '-' || s[0] == '+') {
        negative = (s[0] == '-');
        i = 1;
        if (s.length() == 1) return false;
    }
    long long value = 0;
    for (; i < (int)s.length(); i++) {
        if (s[i] < '0' || s[i] > '9') return false;
        value = value * 10 + (s[i] - '0');
        if (value > 2000000000LL) return false;      // reject huge numbers (no overflow)
    }
    out = (int)(negative ? -value : value);
    return true;
}

bool TextUtil::parseDouble(const std::string& text, double& out) {
    std::string s = trim(text);
    if (s.empty()) return false;
    int i = 0;
    bool negative = false;
    if (s[0] == '-' || s[0] == '+') {
        negative = (s[0] == '-');
        i = 1;
    }
    double value = 0;
    bool seenDigit = false, seenDot = false;
    double scale = 0.1;
    for (; i < (int)s.length(); i++) {
        char c = s[i];
        if (c >= '0' && c <= '9') {
            seenDigit = true;
            if (!seenDot) value = value * 10 + (c - '0');
            else {
                value += (c - '0') * scale;
                scale /= 10;
            }
            if (value > 1e12) return false;
        } else if (c == '.' && !seenDot) {
            seenDot = true;
        } else {
            return false;
        }
    }
    if (!seenDigit) return false;
    out = negative ? -value : value;
    return true;
}

void TextUtil::splitCsv(const std::string& line, DynamicArray<std::string>& out) {
    std::string field;
    for (int i = 0; i < (int)line.length(); i++) {
        if (line[i] == ',') {
            out.add(trim(field));
            field = "";
        } else {
            field += line[i];
        }
    }
    out.add(trim(field));
}

std::string TextUtil::cleanField(const std::string& s) {
    std::string r;
    for (int i = 0; i < (int)s.length(); i++) {
        char c = s[i];
        if (c == ',' || c == '\n' || c == '\r') c = ' ';
        r += c;
    }
    return trim(r);
}

std::string TextUtil::padRight(const std::string& s, int width) {
    if ((int)s.length() >= width) return s.substr(0, width);
    return s + std::string(width - s.length(), ' ');
}

std::string TextUtil::padLeft(const std::string& s, int width) {
    if ((int)s.length() >= width) return s;
    return std::string(width - s.length(), ' ') + s;
}

std::string TextUtil::fixed(double value, int decimals) {
    bool negative = value < 0;
    if (negative) value = -value;
    long long factor = 1;
    for (int i = 0; i < decimals; i++) factor *= 10;
    long long scaled = std::llround(value * factor);
    std::string whole = std::to_string(scaled / factor);
    std::string result = (negative && scaled != 0 ? "-" : "") + whole;
    if (decimals > 0) {
        std::string frac = std::to_string(scaled % factor);
        while ((int)frac.length() < decimals) frac = "0" + frac;
        result += "." + frac;
    }
    return result;
}

std::string TextUtil::money(double value) { return fixed(value, 2); }

std::string TextUtil::currentTime() {
    std::time_t now = std::time(nullptr);
    std::tm* t = std::localtime(&now);
    std::string s;
    int parts[3] = {t->tm_hour, t->tm_min, t->tm_sec};
    for (int i = 0; i < 3; i++) {
        if (i > 0) s += ":";
        if (parts[i] < 10) s += "0";
        s += std::to_string(parts[i]);
    }
    return s;
}
