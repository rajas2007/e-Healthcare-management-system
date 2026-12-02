#pragma once
#include <cstddef>
#include <string>
#include <vector>

#include "repositories/Repositories.h"
#include "services/Permissions.h"

namespace ehc {

struct SystemReport {
    std::size_t patients = 0;
    std::size_t doctors = 0;
    std::size_t appointments = 0;
    std::size_t records = 0;
    std::size_t prescriptions = 0;
    std::size_t bills = 0;
    double totalBillValue = 0;
    // Rows that could not be read are not counted; they are listed here instead.
    std::vector<std::string> warnings;
};

class ReportService {
public:
    ReportService(PatientRepository& patients, DoctorRepository& doctors,
                  AppointmentRepository& appointments, RecordRepository& records,
                  PrescriptionRepository& prescriptions, BillRepository& bills)
        : patients_(patients), doctors_(doctors), appointments_(appointments), records_(records),
          prescriptions_(prescriptions), bills_(bills) {}

    Result<SystemReport> generate(const Session& session) const;

private:
    PatientRepository& patients_;
    DoctorRepository& doctors_;
    AppointmentRepository& appointments_;
    RecordRepository& records_;
    PrescriptionRepository& prescriptions_;
    BillRepository& bills_;
};

// Settings and data utilities (data location, backup).
class DataService {
public:
    explicit DataService(StorageAdmin& storage) : storage_(storage) {}

    Result<std::string> location(const Session& session) const;
    Result<std::string> createBackup(const Session& session) const;

private:
    StorageAdmin& storage_;
};

}  // namespace ehc
