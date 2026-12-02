#include <QApplication>
#include <QMessageBox>

#include <cstdlib>
#include <cstring>
#include <exception>
#include <string>

#include "ui.cpp"

using namespace std;

// ============================================================================
// 8. ENTRY POINT (DESKTOP GUI)
// ============================================================================

int main(int argc, char** argv) {
    QApplication app(argc, argv);

    string dataDir = "data";
    const char* env = getenv("EHEALTHCARE_DATA_DIR");
    if (env && *env) dataDir = env;

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--data-dir") == 0 && i + 1 < argc) {
            dataDir = argv[++i];
        } else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            QMessageBox::information(
                nullptr, "E-Healthcare Usage",
                "Usage: ehealthcare [--data-dir <folder>]\n\n"
                "  --data-dir <folder>  Folder that holds the .dat files.\n"
                "                       Defaults to EHEALTHCARE_DATA_DIR or \"data\".");
            return 0;
        }
    }

    try {
        ehc::FileStorage storage(dataDir);
        ehc::Status initStatus = storage.initialize();
        if (!initStatus) {
            QMessageBox::critical(nullptr, "Startup Error",
                                  QString("Cannot start: %1")
                                      .arg(QString::fromStdString(initStatus.message)));
            return 1;
        }

        ehc::AuthenticationService auth(storage.users(), storage.patients(), ehc::PasswordHasher());
        ehc::PatientService patients(storage.patients());
        ehc::DoctorService doctors(storage.doctors());
        ehc::AppointmentService appointments(storage.appointments(), storage.patients(),
                                             storage.doctors());
        ehc::RecordService records(storage.records(), storage.patients(), storage.doctors());
        ehc::PrescriptionService prescriptions(storage.prescriptions(), storage.patients(),
                                               storage.doctors());
        ehc::BillingService billing(storage.bills(), storage.patients());
        ehc::ReportService reports(storage.patients(), storage.doctors(), storage.appointments(),
                                   storage.records(), storage.prescriptions(), storage.bills());
        ehc::DataService data(storage);

        ehc::Services services(auth, patients, doctors, appointments, records, prescriptions,
                               billing, reports, data);
        ehc::HealthcareWindow window(services);
        window.show();
        return app.exec();
    } catch (const exception& e) {
        QMessageBox::critical(nullptr, "Unexpected Error", QString::fromUtf8(e.what()));
        return 1;
    } catch (...) {
        QMessageBox::critical(nullptr, "Fatal Error", "Unknown fatal error.");
        return 1;
    }
}
