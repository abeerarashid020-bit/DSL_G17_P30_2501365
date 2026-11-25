#ifndef APP_ERROR_H
#define APP_ERROR_H

#include <string>

// One error type for the whole program. Business rules (duplicate SKU,
// not enough stock, ...) and data structure misuse (pop on empty stack)
// throw an AppError; the menu catches it and prints the message, so a
// wrong input never crashes the program.
class AppError {
public:
    explicit AppError(const std::string& message) : msg(message) {}
    const std::string& what() const { return msg; }

private:
    std::string msg;
};

// Thrown by the input helper when the user closes the input stream
// (Ctrl+Z / Ctrl+D). main() catches it, saves and exits cleanly.
class InputClosed {};

#endif
