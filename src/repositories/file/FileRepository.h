#pragma once
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "repositories/Repositories.h"
#include "repositories/file/FileTable.h"

namespace ehc {

// Converts one entity to/from the fields of a '|' delimited line.
// Specialised for every stored type in FileRepositories.cpp.
template <class T>
struct RowCodec;

template <> struct RowCodec<Patient> {
    static std::string encode(const Patient&);
    static std::optional<Patient> decode(const std::vector<std::string>&, std::string& error);
};
template <> struct RowCodec<Doctor> {
    static std::string encode(const Doctor&);
    static std::optional<Doctor> decode(const std::vector<std::string>&, std::string& error);
};
template <> struct RowCodec<Appointment> {
    static std::string encode(const Appointment&);
    static std::optional<Appointment> decode(const std::vector<std::string>&, std::string& error);
};
template <> struct RowCodec<MedicalRecord> {
    static std::string encode(const MedicalRecord&);
    static std::optional<MedicalRecord> decode(const std::vector<std::string>&, std::string& error);
};
template <> struct RowCodec<Prescription> {
    static std::string encode(const Prescription&);
    static std::optional<Prescription> decode(const std::vector<std::string>&, std::string& error);
};
template <> struct RowCodec<Bill> {
    static std::string encode(const Bill&);
    static std::optional<Bill> decode(const std::vector<std::string>&, std::string& error);
};
template <> struct RowCodec<UserAccount> {
    static std::string encode(const UserAccount&);
    static std::optional<UserAccount> decode(const std::vector<std::string>&, std::string& error);
};

template <class T, class Interface = Repository<T>>
class FileRepository : public Interface {
public:
    explicit FileRepository(std::filesystem::path path) : table_(std::move(path)) {}

    Status add(const T& item) override { return table_.appendLine(RowCodec<T>::encode(item)); }

    Result<std::vector<T>> getAll() const override {
        auto lines = table_.readLines();
        if (!lines) return Result<std::vector<T>>::failure(lines.error());
        std::vector<T> items;
        std::vector<std::string> warnings;
        int row = 0;
        for (const auto& line : lines.value()) {
            ++row;
            std::string error;
            auto item = RowCodec<T>::decode(splitFields(line), error);
            if (item) {
                items.push_back(std::move(*item));
            } else {
                warnings.push_back(table_.path().filename().string() + " row " +
                                   std::to_string(row) + " skipped: " + error);
            }
        }
        return Result<std::vector<T>>::success(std::move(items), std::move(warnings));
    }

    Result<std::optional<T>> findById(int id) const override {
        auto all = getAll();
        if (!all) return Result<std::optional<T>>::failure(all.error());
        for (const auto& item : all.value())
            if (item.id() == id) return Result<std::optional<T>>::success(item);
        return Result<std::optional<T>>::success(std::nullopt);
    }

protected:
    // Replaces the first stored row with the same id. Rows that cannot be
    // parsed are copied back unchanged, so nothing is lost by a rewrite.
    Status replaceById(const T& replacement) {
        auto lines = table_.readLines();
        if (!lines) return lines.status();
        std::vector<std::string> out;
        bool replaced = false;
        for (const auto& line : lines.value()) {
            std::string error;
            auto item = RowCodec<T>::decode(splitFields(line), error);
            if (!replaced && item && item->id() == replacement.id()) {
                out.push_back(RowCodec<T>::encode(replacement));
                replaced = true;
            } else {
                out.push_back(line);
            }
        }
        if (!replaced) return Status::failure("Record not found.");
        return table_.rewrite(out);
    }

    FileTable table_;
};

}  // namespace ehc
