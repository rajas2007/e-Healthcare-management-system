#pragma once
// Low-level access to one legacy-style text file: one record per line, fields
// separated by '|'. (Despite the .dat extension the original files are text.)
#include <filesystem>
#include <string>
#include <vector>

#include "common/Result.h"

namespace ehc {

class FileTable {
public:
    explicit FileTable(std::filesystem::path path) : path_(std::move(path)) {}

    const std::filesystem::path& path() const { return path_; }

    // Creates an empty file if it does not exist (never touches existing content).
    Status ensureExists() const;
    // Non-blank lines; a missing file counts as empty.
    Result<std::vector<std::string>> readLines() const;
    Status appendLine(const std::string& line) const;
    // Writes to a temporary file first, then replaces the original, so a failed
    // write cannot truncate existing data.
    Status rewrite(const std::vector<std::string>& lines) const;

private:
    std::filesystem::path path_;
};

// Unlike strtok() in the original, empty fields are preserved.
std::vector<std::string> splitFields(const std::string& line);
std::string joinFields(const std::vector<std::string>& fields);

bool parseInt(const std::string& text, int& out);
bool parseDouble(const std::string& text, double& out);
std::string formatDouble(double value);  // fixed, 2 decimals

}  // namespace ehc
