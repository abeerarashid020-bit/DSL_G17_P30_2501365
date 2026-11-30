#ifndef ID_UTIL_H
#define ID_UTIL_H

#include <string>
#include "TextUtil.h"

// Builds and reads ids such as B000042, M000007, A000003.
class IdUtil {
public:
    static std::string make(const std::string& prefix, int number) {
        std::string digits = std::to_string(number);
        while (digits.length() < 6) digits = "0" + digits;
        return prefix + digits;
    }

    // Returns the number inside an id with the given prefix, or 0 if the id
    // has another format (ids from an outside dataset are still accepted).
    static int numberOf(const std::string& id, const std::string& prefix) {
        if (id.length() <= prefix.length() || id.compare(0, prefix.length(), prefix) != 0) return 0;
        std::string rest = id.substr(prefix.length());
        int value = 0;
        if (!TextUtil::isDigits(rest) || !TextUtil::parseInt(rest, value)) return 0;
        return value;
    }
};

#endif
