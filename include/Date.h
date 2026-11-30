#ifndef DATE_H
#define DATE_H

#include <string>

// Calendar date stored as year/month/day. A default-constructed Date is
// "not set" (used for batches without an expiry date).
// Dates are compared by converting them to a day number, so "days until
// expiry" is a simple subtraction.
class Date {
public:
    Date();
    Date(int year, int month, int day);   // assumes a valid date

    // Parses "YYYY-MM-DD". Returns false for any bad format or impossible date.
    static bool parse(const std::string& text, Date& out);
    static bool isValid(int year, int month, int day);
    static Date systemToday();            // today's date from the computer clock

    bool isSet() const { return set; }
    long toDayNumber() const;             // days since 1970-01-01
    static Date fromDayNumber(long days);
    Date addDays(int days) const;
    int daysUntil(const Date& other) const;   // other - this, in days
    std::string toString() const;         // "YYYY-MM-DD", or "" when not set

    bool operator<(const Date& o) const { return toDayNumber() < o.toDayNumber(); }
    bool operator<=(const Date& o) const { return toDayNumber() <= o.toDayNumber(); }
    bool operator==(const Date& o) const { return set == o.set && (!set || toDayNumber() == o.toDayNumber()); }

private:
    int y, m, d;
    bool set;
};

#endif
