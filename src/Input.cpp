#include "../include/Input.h"
#include <iostream>
#include "../include/AppError.h"
#include "../include/TextUtil.h"

std::string Input::line(const std::string& prompt) {
    std::cout << prompt;
    std::string s;
    if (!std::getline(std::cin, s)) throw InputClosed();
    return TextUtil::trim(s);
}

std::string Input::text(const std::string& prompt, bool allowEmpty, int maxLength) {
    while (true) {
        std::string s = TextUtil::cleanField(line(prompt));
        if (s.empty() && !allowEmpty) {
            std::cout << "  Input cannot be empty. Please try again.\n";
            continue;
        }
        if ((int)s.length() > maxLength) {
            std::cout << "  Too long (maximum " << maxLength << " characters).\n";
            continue;
        }
        return s;
    }
}

int Input::integer(const std::string& prompt, int minValue, int maxValue) {
    while (true) {
        std::string s = line(prompt);
        int value = 0;
        if (!TextUtil::parseInt(s, value)) {
            std::cout << "  Please enter a whole number.\n";
        } else if (value < minValue || value > maxValue) {
            std::cout << "  Please enter a number from " << minValue << " to " << maxValue << ".\n";
        } else {
            return value;
        }
    }
}

double Input::decimal(const std::string& prompt, double minValue, double maxValue) {
    while (true) {
        std::string s = line(prompt);
        double value = 0;
        if (!TextUtil::parseDouble(s, value)) {
            std::cout << "  Please enter a number (for example 12.50).\n";
        } else if (value < minValue || value > maxValue) {
            std::cout << "  Please enter a value from " << TextUtil::money(minValue) << " to "
                      << TextUtil::money(maxValue) << ".\n";
        } else {
            return value;
        }
    }
}

Date Input::date(const std::string& prompt, bool optional) {
    while (true) {
        std::string s = line(prompt);
        if (s.empty() && optional) return Date();
        Date d;
        if (Date::parse(s, d)) return d;
        std::cout << "  Please enter a real date in the form YYYY-MM-DD"
                  << (optional ? " (or leave it blank)" : "") << ".\n";
    }
}

bool Input::yesNo(const std::string& prompt) {
    while (true) {
        std::string s = TextUtil::toLower(line(prompt + " (y/n): "));
        if (s == "y" || s == "yes") return true;
        if (s == "n" || s == "no") return false;
        std::cout << "  Please answer y or n.\n";
    }
}

void Input::pause() {
    line("\nPress Enter to continue...");
}
