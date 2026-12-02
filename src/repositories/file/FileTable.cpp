#include "repositories/file/FileTable.h"

#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace ehc {

namespace fs = std::filesystem;

Status FileTable::ensureExists() const {
    std::error_code ec;
    if (fs::exists(path_, ec)) return Status::success();
    std::ofstream out(path_, std::ios::app);
    if (!out) return Status::failure("Cannot create data file: " + path_.string());
    return Status::success();
}

Result<std::vector<std::string>> FileTable::readLines() const {
    std::error_code ec;
    if (!fs::exists(path_, ec)) return Result<std::vector<std::string>>::success({});

    std::ifstream in(path_);
    if (!in) return Result<std::vector<std::string>>::failure("Cannot read data file: " + path_.string());

    std::vector<std::string> lines;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.find_first_not_of(" \t") == std::string::npos) continue;
        lines.push_back(line);
    }
    return Result<std::vector<std::string>>::success(std::move(lines));
}

Status FileTable::appendLine(const std::string& line) const {
    // If a hand-edited file does not end with a newline, add one first so the
    // new record does not get glued to the last line.
    bool needsNewline = false;
    {
        std::ifstream in(path_, std::ios::binary | std::ios::ate);
        if (in && in.tellg() > 0) {
            in.seekg(-1, std::ios::end);
            char last = 0;
            in.get(last);
            needsNewline = (last != '\n');
        }
    }
    std::ofstream out(path_, std::ios::app | std::ios::binary);
    if (!out) return Status::failure("Cannot open data file for writing: " + path_.string());
    if (needsNewline) out << '\n';
    out << line << '\n';
    out.flush();
    if (!out) return Status::failure("Failed to write to data file: " + path_.string());
    return Status::success();
}

Status FileTable::rewrite(const std::vector<std::string>& lines) const {
    fs::path tmp = path_;
    tmp += ".tmp";
    {
        std::ofstream out(tmp, std::ios::trunc | std::ios::binary);
        if (!out) return Status::failure("Cannot create temporary file: " + tmp.string());
        for (const auto& l : lines) out << l << '\n';
        out.flush();
        if (!out) {
            std::error_code ignore;
            fs::remove(tmp, ignore);
            return Status::failure("Failed to write temporary file: " + tmp.string());
        }
    }
    std::error_code ec;
    fs::rename(tmp, path_, ec);
    if (ec) {
        std::error_code ignore;
        fs::remove(tmp, ignore);
        return Status::failure("Cannot replace data file " + path_.string() + ": " + ec.message());
    }
    return Status::success();
}

std::vector<std::string> splitFields(const std::string& line) {
    std::vector<std::string> fields;
    std::string current;
    for (char c : line) {
        if (c == '|') {
            fields.push_back(current);
            current.clear();
        } else {
            current += c;
        }
    }
    fields.push_back(current);
    return fields;
}

std::string joinFields(const std::vector<std::string>& fields) {
    std::string out;
    for (std::size_t i = 0; i < fields.size(); ++i) {
        if (i) out += '|';
        out += fields[i];
    }
    return out;
}

bool parseInt(const std::string& text, int& out) {
    if (text.empty()) return false;
    errno = 0;
    char* end = nullptr;
    long v = std::strtol(text.c_str(), &end, 10);
    if (errno != 0 || end == text.c_str() || *end != '\0') return false;
    if (v < -2147483647L || v > 2147483647L) return false;
    out = static_cast<int>(v);
    return true;
}

bool parseDouble(const std::string& text, double& out) {
    if (text.empty()) return false;
    errno = 0;
    char* end = nullptr;
    double v = std::strtod(text.c_str(), &end);
    if (errno != 0 || end == text.c_str() || *end != '\0' || !std::isfinite(v)) return false;
    out = v;
    return true;
}

std::string formatDouble(double value) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(2) << value;
    return out.str();
}

}  // namespace ehc
