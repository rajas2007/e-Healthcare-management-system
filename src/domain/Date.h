#pragma once
#include <string>

namespace ehc {

class Date {
public:
    Date() : day_(1), month_(1), year_(2026) {}  // same default as the original
    Date(int day, int month, int year) : day_(day), month_(month), year_(year) {}

    int day() const { return day_; }
    int month() const { return month_; }
    int year() const { return year_; }

    // True for a real calendar date (leap years included).
    bool isValid() const;
    std::string toString() const;  // D/M/YYYY, like the original display()

    static bool isLeapYear(int year);
    static int daysInMonth(int month, int year);

    // Operator overloading (OOP concept kept from the original).
    bool operator==(const Date& other) const {
        return day_ == other.day_ && month_ == other.month_ && year_ == other.year_;
    }
    bool operator!=(const Date& other) const { return !(*this == other); }

private:
    int day_;
    int month_;
    int year_;
};

}  // namespace ehc
