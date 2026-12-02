#include "domain/Format.h"

#include <iomanip>

namespace ehc {

const std::string& divider() {
    static const std::string d(62, '-');
    return d;
}

std::string formatMoney(double amount) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(2) << amount;
    return out.str();
}

}  // namespace ehc
