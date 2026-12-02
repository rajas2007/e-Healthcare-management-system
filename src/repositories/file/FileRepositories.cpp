#include <algorithm>
#include <chrono>
#include <ctime>
#include <fstream>

#include "repositories/file/FileRepository.h"
#include "repositories/file/FileStorage.h"

namespace ehc {

namespace fs = std::filesystem;

namespace {

std::string countError(std::size_t expected, std::size_t found) {
    return "expected " + std::to_string(expected) + " fields but found " + std::to_string(found);
}

bool toInt(const std::vector<std::string>& f, std::size_t i, int& out, std::string& error,
           const char* name) {
    if (parseInt(f[i], out)) return true;
    error = std::string("invalid number in field '") + name + "'";
    return false;
}

bool toDouble(const std::vector<std::string>& f, std::size_t i, double& out, std::string& error,
              const char* name) {
    if (parseDouble(f[i], out)) return true;
    error = std::string("invalid amount in field '") + name + "'";
    return false;
}

}  // namespace

// ---------------------------------------------------------------- Patient
// id|name|age|gender|phone|email|bloodGroup|problem|emergencyContact
std::string RowCodec<Patient>::encode(const Patient& p) {
    return joinFields({std::to_string(p.id()), p.name(), std::to_string(p.age()), p.gender(),
                       p.phone(), p.email(), p.bloodGroup(), p.problem(), p.emergencyContact()});
}

std::optional<Patient> RowCodec<Patient>::decode(const std::vector<std::string>& f,
                                                 std::string& error) {
    if (f.size() != 9) { error = countError(9, f.size()); return std::nullopt; }
    int id = 0, age = 0;
    if (!toInt(f, 0, id, error, "id") || !toInt(f, 2, age, error, "age")) return std::nullopt;
    return Patient(id, f[1], age, f[3], f[4], f[5], f[6], f[7], f[8]);
}

// ----------------------------------------------------------------- Doctor
// id|name|age|gender|phone|email|specialization|consultationFee
std::string RowCodec<Doctor>::encode(const Doctor& d) {
    return joinFields({std::to_string(d.id()), d.name(), std::to_string(d.age()), d.gender(),
                       d.phone(), d.email(), d.specialization(),
                       formatDouble(d.consultationFee())});
}

std::optional<Doctor> RowCodec<Doctor>::decode(const std::vector<std::string>& f,
                                               std::string& error) {
    if (f.size() != 8) { error = countError(8, f.size()); return std::nullopt; }
    int id = 0, age = 0;
    double fee = 0;
    if (!toInt(f, 0, id, error, "id") || !toInt(f, 2, age, error, "age") ||
        !toDouble(f, 7, fee, error, "fee"))
        return std::nullopt;
    return Doctor(id, f[1], age, f[3], f[4], f[5], f[6], fee);
}

// ------------------------------------------------------------ Appointment
// id|patientId|doctorId|day|month|year|hour|reason|status
std::string RowCodec<Appointment>::encode(const Appointment& a) {
    return joinFields({std::to_string(a.id()), std::to_string(a.patientId()),
                       std::to_string(a.doctorId()), std::to_string(a.date().day()),
                       std::to_string(a.date().month()), std::to_string(a.date().year()),
                       std::to_string(a.hour()), a.reason(),
                       a.isCancelled() ? "CANCELLED" : "BOOKED"});
}

std::optional<Appointment> RowCodec<Appointment>::decode(const std::vector<std::string>& f,
                                                         std::string& error) {
    if (f.size() != 9) { error = countError(9, f.size()); return std::nullopt; }
    int id = 0, pid = 0, did = 0, d = 0, m = 0, y = 0, hour = 0;
    if (!toInt(f, 0, id, error, "appointmentId") || !toInt(f, 1, pid, error, "patientId") ||
        !toInt(f, 2, did, error, "doctorId") || !toInt(f, 3, d, error, "day") ||
        !toInt(f, 4, m, error, "month") || !toInt(f, 5, y, error, "year") ||
        !toInt(f, 6, hour, error, "hour"))
        return std::nullopt;
    AppointmentStatus st;
    if (f[8] == "BOOKED") st = AppointmentStatus::Booked;
    else if (f[8] == "CANCELLED") st = AppointmentStatus::Cancelled;
    else { error = "unknown status '" + f[8] + "'"; return std::nullopt; }
    return Appointment(id, pid, did, Date(d, m, y), hour, f[7], st);
}

// ----------------------------------------------------------- MedicalRecord
// id|patientId|doctorId|day|month|year|diagnosis|treatment|testResult|notes
std::string RowCodec<MedicalRecord>::encode(const MedicalRecord& r) {
    return joinFields({std::to_string(r.id()), std::to_string(r.patientId()),
                       std::to_string(r.doctorId()), std::to_string(r.visitDate().day()),
                       std::to_string(r.visitDate().month()), std::to_string(r.visitDate().year()),
                       r.diagnosis(), r.treatment(), r.testResult(), r.notes()});
}

std::optional<MedicalRecord> RowCodec<MedicalRecord>::decode(const std::vector<std::string>& f,
                                                             std::string& error) {
    if (f.size() != 10) { error = countError(10, f.size()); return std::nullopt; }
    int id = 0, pid = 0, did = 0, d = 0, m = 0, y = 0;
    if (!toInt(f, 0, id, error, "recordId") || !toInt(f, 1, pid, error, "patientId") ||
        !toInt(f, 2, did, error, "doctorId") || !toInt(f, 3, d, error, "day") ||
        !toInt(f, 4, m, error, "month") || !toInt(f, 5, y, error, "year"))
        return std::nullopt;
    return MedicalRecord(id, pid, did, Date(d, m, y), f[6], f[7], f[8], f[9]);
}

// ----------------------------------------------------------- Prescription
// Legacy (7 fields): id|patientId|doctorId|day|month|year|instructions
//   The original program never wrote the medicine to disk (a defect).
// Current (11 fields): the legacy fields followed by
//   medicineName|dosage|frequency|durationDays
// Legacy rows still load (with an empty medicine); the old program can still
// read the new rows because it ignores extra fields.
std::string RowCodec<Prescription>::encode(const Prescription& p) {
    return joinFields({std::to_string(p.id()), std::to_string(p.patientId()),
                       std::to_string(p.doctorId()), std::to_string(p.date().day()),
                       std::to_string(p.date().month()), std::to_string(p.date().year()),
                       p.instructions(), p.medicine().name(), p.medicine().dosage(),
                       p.medicine().frequency(), std::to_string(p.medicine().durationDays())});
}

std::optional<Prescription> RowCodec<Prescription>::decode(const std::vector<std::string>& f,
                                                           std::string& error) {
    if (f.size() != 7 && f.size() != 11) {
        error = "expected 7 or 11 fields but found " + std::to_string(f.size());
        return std::nullopt;
    }
    int id = 0, pid = 0, did = 0, d = 0, m = 0, y = 0;
    if (!toInt(f, 0, id, error, "prescriptionId") || !toInt(f, 1, pid, error, "patientId") ||
        !toInt(f, 2, did, error, "doctorId") || !toInt(f, 3, d, error, "day") ||
        !toInt(f, 4, m, error, "month") || !toInt(f, 5, y, error, "year"))
        return std::nullopt;
    Medicine medicine;
    if (f.size() == 11) {
        int days = 0;
        if (!toInt(f, 10, days, error, "durationDays")) return std::nullopt;
        medicine = Medicine(f[7], f[8], f[9], days);
    }
    return Prescription(id, pid, did, Date(d, m, y), medicine, f[6]);
}

// ------------------------------------------------------------------- Bill
// id|patientId|consultation|medicine|tests|room|discount|tax|total|status
std::string RowCodec<Bill>::encode(const Bill& b) {
    return joinFields({std::to_string(b.id()), std::to_string(b.patientId()),
                       formatDouble(b.consultation()), formatDouble(b.medicineCharge()),
                       formatDouble(b.testCharge()), formatDouble(b.roomCharge()),
                       formatDouble(b.discount()), formatDouble(b.tax()), formatDouble(b.total()),
                       b.status() == PaymentStatus::Paid ? "PAID" : "UNPAID"});
}

std::optional<Bill> RowCodec<Bill>::decode(const std::vector<std::string>& f, std::string& error) {
    if (f.size() != 10) { error = countError(10, f.size()); return std::nullopt; }
    int id = 0, pid = 0;
    double v[7] = {0, 0, 0, 0, 0, 0, 0};
    if (!toInt(f, 0, id, error, "billId") || !toInt(f, 1, pid, error, "patientId")) return std::nullopt;
    static const char* const names[7] = {"consultation", "medicine", "tests", "room",
                                         "discount",     "tax",      "total"};
    for (std::size_t i = 0; i < 7; ++i)
        if (!toDouble(f, i + 2, v[i], error, names[i])) return std::nullopt;
    PaymentStatus st;
    if (f[9] == "PAID") st = PaymentStatus::Paid;
    else if (f[9] == "UNPAID") st = PaymentStatus::Unpaid;
    else { error = "unknown status '" + f[9] + "'"; return std::nullopt; }
    return Bill::restore(id, pid, v[0], v[1], v[2], v[3], v[4], v[5], v[6], st);
}

// ------------------------------------------------------------ UserAccount
// username|ROLE|linkedPatientId|iterations|saltHex|hashHex
std::string RowCodec<UserAccount>::encode(const UserAccount& u) {
    return joinFields({u.username, roleToString(u.role), std::to_string(u.linkedPatientId),
                       std::to_string(u.password.iterations), u.password.saltHex,
                       u.password.hashHex});
}

std::optional<UserAccount> RowCodec<UserAccount>::decode(const std::vector<std::string>& f,
                                                         std::string& error) {
    if (f.size() != 6) { error = countError(6, f.size()); return std::nullopt; }
    auto role = roleFromString(f[1]);
    if (!role) { error = "unknown role '" + f[1] + "'"; return std::nullopt; }
    UserAccount u;
    u.username = f[0];
    u.role = *role;
    if (!toInt(f, 2, u.linkedPatientId, error, "linkedPatientId") ||
        !toInt(f, 3, u.password.iterations, error, "iterations"))
        return std::nullopt;
    u.password.saltHex = f[4];
    u.password.hashHex = f[5];
    return u;
}

// ------------------------------------------------------- Concrete classes
namespace {

class FileAppointmentRepository final : public FileRepository<Appointment, AppointmentRepository> {
public:
    using FileRepository::FileRepository;
    Status update(const Appointment& appointment) override { return replaceById(appointment); }
};

class FileUserRepository final : public UserRepository {
public:
    explicit FileUserRepository(fs::path path) : table_(std::move(path)) {}

    Status add(const UserAccount& user) override {
        return table_.appendLine(RowCodec<UserAccount>::encode(user));
    }

    Status update(const UserAccount& user) override {
        auto lines = table_.readLines();
        if (!lines) return lines.status();
        std::vector<std::string> out;
        bool replaced = false;
        for (const auto& line : lines.value()) {
            std::string error;
            auto existing = RowCodec<UserAccount>::decode(splitFields(line), error);
            if (!replaced && existing && existing->username == user.username) {
                out.push_back(RowCodec<UserAccount>::encode(user));
                replaced = true;
            } else {
                out.push_back(line);
            }
        }
        if (!replaced) return Status::failure("User not found.");
        return table_.rewrite(out);
    }

    Result<std::vector<UserAccount>> getAll() const override {
        auto lines = table_.readLines();
        if (!lines) return Result<std::vector<UserAccount>>::failure(lines.error());
        std::vector<UserAccount> users;
        std::vector<std::string> warnings;
        int row = 0;
        for (const auto& line : lines.value()) {
            ++row;
            std::string error;
            auto u = RowCodec<UserAccount>::decode(splitFields(line), error);
            if (u) users.push_back(std::move(*u));
            else warnings.push_back("users.dat row " + std::to_string(row) + " skipped: " + error);
        }
        return Result<std::vector<UserAccount>>::success(std::move(users), std::move(warnings));
    }

    Result<std::optional<UserAccount>> findByUsername(const std::string& username) const override {
        auto all = getAll();
        if (!all) return Result<std::optional<UserAccount>>::failure(all.error());
        for (const auto& u : all.value())
            if (u.username == username) return Result<std::optional<UserAccount>>::success(u);
        return Result<std::optional<UserAccount>>::success(std::nullopt);
    }

private:
    FileTable table_;
};

std::string timestamp() {
    std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y%m%d-%H%M%S", &tm);
    return buf;
}

}  // namespace

const char* const FileStorage::kFileNames[7] = {"patients.dat",      "doctors.dat", "appointments.dat",
                                                "records.dat",       "prescriptions.dat",
                                                "bills.dat",         "users.dat"};

FileStorage::FileStorage(fs::path dataDirectory)
    : dir_(std::move(dataDirectory)),
      patients_(std::make_unique<FileRepository<Patient>>(dir_ / kFileNames[0])),
      doctors_(std::make_unique<FileRepository<Doctor>>(dir_ / kFileNames[1])),
      appointments_(std::make_unique<FileAppointmentRepository>(dir_ / kFileNames[2])),
      records_(std::make_unique<FileRepository<MedicalRecord>>(dir_ / kFileNames[3])),
      prescriptions_(std::make_unique<FileRepository<Prescription>>(dir_ / kFileNames[4])),
      bills_(std::make_unique<FileRepository<Bill>>(dir_ / kFileNames[5])),
      users_(std::make_unique<FileUserRepository>(dir_ / kFileNames[6])) {}

FileStorage::~FileStorage() = default;

Status FileStorage::initialize() {
    std::error_code ec;
    fs::create_directories(dir_, ec);
    if (ec) return Status::failure("Cannot create data directory " + dir_.string() + ": " + ec.message());
    for (const char* name : kFileNames) {
        Status s = FileTable(dir_ / name).ensureExists();
        if (!s) return s;
    }
    return Status::success();
}

Result<std::string> FileStorage::createBackup() {
    std::error_code ec;
    fs::path base = dir_ / "backups";
    fs::create_directories(base, ec);
    if (ec) return Result<std::string>::failure("Cannot create backup folder: " + ec.message());

    fs::path target;
    for (int n = 0; n < 100; ++n) {
        target = base / (timestamp() + (n ? "-" + std::to_string(n) : ""));
        if (fs::create_directory(target, ec)) break;
        if (ec) return Result<std::string>::failure("Cannot create backup folder: " + ec.message());
        target.clear();
    }
    if (target.empty()) return Result<std::string>::failure("Cannot find a free backup folder name.");

    for (const char* name : kFileNames) {
        fs::path src = dir_ / name;
        if (!fs::exists(src, ec)) continue;
        fs::copy_file(src, target / name, fs::copy_options::none, ec);
        if (ec) return Result<std::string>::failure(std::string("Backup failed while copying ") + name + ": " + ec.message());
    }
    return Result<std::string>::success(target.string());
}

}  // namespace ehc
