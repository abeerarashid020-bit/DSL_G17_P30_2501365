#ifndef TEXT_UTIL_H
#define TEXT_UTIL_H

#include <string>
#include "DynamicArray.h"

// Small string helpers written by hand (only <string> is used).
class TextUtil {
public:
    static std::string trim(const std::string& s);
    static std::string toUpper(const std::string& s);
    static std::string toLower(const std::string& s);
    static bool isDigits(const std::string& s);

    // Strict number parsing: the whole string must be a valid number.
    static bool parseInt(const std::string& s, int& out);
    static bool parseDouble(const std::string& s, double& out);

    // Splits one CSV line on commas (fields never contain commas because
    // cleanField() removes them before saving).
    static void splitCsv(const std::string& line, DynamicArray<std::string>& out);
    static std::string cleanField(const std::string& s);

    // Fixed-width column output for console tables.
    static std::string padRight(const std::string& s, int width);
    static std::string padLeft(const std::string& s, int width);
    static std::string money(double value);          // 2 decimal places
    static std::string fixed(double value, int decimals);

    static std::string currentTime();                  // "HH:MM:SS"
};

#endif
