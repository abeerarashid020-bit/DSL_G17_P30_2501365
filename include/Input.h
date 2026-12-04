#ifndef INPUT_H
#define INPUT_H

#include <string>
#include "Date.h"

// Safe console input. Every read is a whole line that is then checked, so
// letters instead of numbers, empty input or huge numbers never crash the
// program: the user is simply asked again.
class Input {
public:
    static std::string line(const std::string& prompt);   // raw line; throws InputClosed on end of input
    static std::string text(const std::string& prompt, bool allowEmpty, int maxLength);
    static int integer(const std::string& prompt, int minValue, int maxValue);
    static double decimal(const std::string& prompt, double minValue, double maxValue);
    static Date date(const std::string& prompt, bool optional);   // YYYY-MM-DD, blank allowed if optional
    static bool yesNo(const std::string& prompt);
    static void pause();
};

#endif
