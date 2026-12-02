#include <cstring>
#include <iostream>

#include "app/DataPath.h"
#include "repositories/file/FileStorage.h"
#include "services/Permissions.h"
#include "ui/Console.h"
#include "ui/ConsoleApp.h"

namespace {

void printUsage() {
    std::cout << "E-Healthcare Management System\n\n"
                 "Usage: ehealthcare [--data-dir <folder>]\n\n"
                 "  --data-dir <folder>  Folder that holds the .dat files.\n"
                 "                       Use \".\" to keep using .dat files from the current folder\n"
                 "                       (the location the original program used).\n"
                 "Environment: EHEALTHCARE_DATA_DIR is used when --data-dir is not given.\n"
                 "Default: a per-user application data folder (shown in Settings & Data).\n";
}

}  // namespace

int main(int argc, char** argv) {
    std::filesystem::path dataDir = ehc::defaultDataDirectory();
    if (const char* env = std::getenv("EHEALTHCARE_DATA_DIR"); env && *env) dataDir = env;

    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--data-dir") == 0 && i + 1 < argc) {
            dataDir = argv[++i];
        } else if (std::strcmp(argv[i], "--help") == 0 || std::strcmp(argv[i], "-h") == 0) {
            printUsage();
            return 0;
        } else {
            std::cerr << "Unknown option: " << argv[i] << "\n\n";
            printUsage();
            return 2;
        }
    }

    try {
        ehc::FileStorage storage(dataDir);
        if (ehc::Status s = storage.initialize(); !s) {
            std::cerr << "Cannot start: " << s.message << "\n";
            return 1;
        }

        ehc::AuthenticationService auth(storage.users(), storage.patients(), ehc::PasswordHasher());
        ehc::PatientService patients(storage.patients());
        ehc::DoctorService doctors(storage.doctors());
        ehc::AppointmentService appointments(storage.appointments(), storage.patients(), storage.doctors());
        ehc::RecordService records(storage.records(), storage.patients(), storage.doctors());
        ehc::PrescriptionService prescriptions(storage.prescriptions(), storage.patients(), storage.doctors());
        ehc::BillingService billing(storage.bills(), storage.patients());
        ehc::ReportService reports(storage.patients(), storage.doctors(), storage.appointments(),
                                   storage.records(), storage.prescriptions(), storage.bills());
        ehc::DataService data(storage);

        ehc::ConsoleApp app({auth, patients, doctors, appointments, records, prescriptions, billing,
                             reports, data});
        return app.run();
    } catch (const ehc::console::InputClosed&) {
        std::cout << "\n\nInput closed. Goodbye.\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Unexpected error: " << e.what() << "\n";
        return 1;
    }
}
