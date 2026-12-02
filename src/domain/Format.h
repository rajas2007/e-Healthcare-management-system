#pragma once
#include <sstream>
#include <string>

namespace ehc {

const std::string& divider();               // 62 dashes, as in the original UI
std::string formatMoney(double amount);     // fixed, two decimals (no "Rs." prefix)

// Template function (OOP concept kept from the original showTemplate()).
template <class T>
std::string describeValue(const T& value) {
    std::ostringstream out;
    out << "Template received value: " << value << "\n";
    return out.str();
}

}  // namespace ehc
