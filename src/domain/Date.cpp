#include "domain/Date.h"

namespace ehc {

bool Date::isLeapYear(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }

int Date::daysInMonth(int m, int y) {
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (m < 1 || m > 12) return 0;
    if (m == 2 && isLeapYear(y)) return 29;
    return days[m - 1];
}

bool Date::isValid() const {
    return month_ >= 1 && month_ <= 12 && day_ >= 1 && day_ <= daysInMonth(month_, year_);
}

std::string Date::toString() const {
    return std::to_string(day_) + "/" + std::to_string(month_) + "/" + std::to_string(year_);
}

}  // namespace ehc
