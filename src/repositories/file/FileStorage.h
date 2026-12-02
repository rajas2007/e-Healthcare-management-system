#pragma once
#include <filesystem>
#include <memory>

#include "repositories/Repositories.h"

namespace ehc {

// The active storage backend: the legacy text files (patients.dat, ...) inside
// one data directory. Also provides the settings/backup utilities.
class FileStorage final : public StorageAdmin {
public:
    explicit FileStorage(std::filesystem::path dataDirectory);
    ~FileStorage() override;

    // Creates the directory and any missing (empty) data files.
    Status initialize();

    PatientRepository& patients() { return *patients_; }
    DoctorRepository& doctors() { return *doctors_; }
    AppointmentRepository& appointments() { return *appointments_; }
    RecordRepository& records() { return *records_; }
    PrescriptionRepository& prescriptions() { return *prescriptions_; }
    BillRepository& bills() { return *bills_; }
    UserRepository& users() { return *users_; }

    std::string location() const override { return dir_.string(); }
    Result<std::string> createBackup() override;

    static const char* const kFileNames[7];

private:
    std::filesystem::path dir_;
    std::unique_ptr<PatientRepository> patients_;
    std::unique_ptr<DoctorRepository> doctors_;
    std::unique_ptr<AppointmentRepository> appointments_;
    std::unique_ptr<RecordRepository> records_;
    std::unique_ptr<PrescriptionRepository> prescriptions_;
    std::unique_ptr<BillRepository> bills_;
    std::unique_ptr<UserRepository> users_;
};

}  // namespace ehc
